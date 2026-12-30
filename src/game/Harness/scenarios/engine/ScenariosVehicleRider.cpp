/**
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * MaNGOS is a full featured server for World of Warcraft, supporting
 * the following clients: 1.12.x, 2.4.3, 3.3.5a, 4.3.4a and 5.4.8
 *
 * Copyright (C) 2005-2026 MaNGOS <https://www.getmangos.eu>
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program. If not, see <https://www.gnu.org/licenses/>.
 *
 * World of Warcraft, and all World of Warcraft or Warcraft art, images,
 * and lore are copyrighted by Blizzard Entertainment, Inc.
 */

#include "Harness/Scenario.h"
#include "Harness/Harness.h"
#include "data/dbc/DBCStores.h"
#include "entities/creature/Creature.h"
#include "entities/creature/TemporarySummon.h"
#include "data/records/CreatureRecords.h"
#include "entities/creature/Vehicle.h"
#include "entities/motion/MotionMaster.h"
#include "entities/player/Player.h"
#include "entities/unit/UnitAuras.h"
#include "entities/unit/UnitCombat.h"
#include "spells/auras/SpellAuras.h"
#include "maps/Map.h"
#include "maps/grid/CellImpl.h"
#include "movement/MoveSpline.h"
#include "session/WorldSession.h"
#include "session/handlers/entities/MovementHandlers.h"
#include "State.h"
#include "Time/GameTime.h"
#include "WorldPacket.h"
#include "wire/TeleportCodec.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <memory>
#include <string>
#include <utility>
#include <vector>

// Where a rider is: its world position and grid cell while it sits, where an outsider's chase goes, and how it leaves.
namespace Harness
{
    namespace
    {
        const uint32 DEMOLISHER = 28094;
        const uint32 TRANSPORT = 31881;    ///< carries a turret, which carries a rider
        const uint32 RIDER_WOLF = 69;
        const float RIDE_X = -3122.6f, RIDE_Y = -261.3f, RIDE_Z = 46.0f;

        float Flat(Geometry::Placement const& at, float x, float y)
        {
            const float dx = at.X() - x, dy = at.Y() - y;
            return std::sqrt(dx * dx + dy * dy);
        }

        /// How far `rider` stands from the world point of its seat on the vehicle carrying it; -1 when it rides nothing.
        float OffSeat(Unit* rider)
        {
            TransportInfo const* ride = rider ? rider->GetTransportInfo() : NULL;
            if (!ride)
            {
                return -1.0f;
            }
            Geometry::Placement const& seat = ride->Seat();
            float x, y, z, o;
            static_cast<Unit*>(ride->GetTransport())->GetVehicleInfo()->CalculateGlobalPositionOf(
                seat.X(), seat.Y(), seat.Z(), seat.Facing(), x, y, z, o);
            return Flat(rider->Where(), x, y);
        }

        /// The first free seat of `vehicle` for `rider` that does not give control, else the first free one; -1 when none.
        int FreeSeat(Unit* vehicle, Unit* rider)
        {
            VehicleInfo* seats = vehicle->GetVehicleInfo();
            int any = -1;
            for (uint8 seat = 0; seats && seat < 8; ++seat)
            {
                if (!seats->IsSeatAvailableFor(rider, seat))
                {
                    continue;
                }
                if (!(seats->GetSeatEntry(seat)->Flags & SEAT_FLAG_CAN_CONTROL))
                {
                    return seat;
                }
                any = any < 0 ? seat : any;
            }
            return any;
        }

        /// `rider` casts the ride spell on `vehicle`, as an accessory does, into its first free seat without control.
        void RideBySpell(Unit* rider, Unit* vehicle)
        {
            int32 seat = FreeSeat(vehicle, rider) + 1;
            rider->CastCustomSpell(vehicle, SPELL_RIDE_VEHICLE_HARDCODED, &seat, NULL, NULL, true);
        }

        /// Takes `c`'s wander off it: it stands where it is until the scenario moves it.
        void Park(Creature* c)
        {
            c->SetDefaultMovementType(CREATURE_MOVEMENT_IDLE);
            c->GetMotionMaster()->Initialize();
        }

        /// The client's answer to a near teleport, through its packet's handler; without it a player never lands.
        void LandTeleport(Player& p)
        {
            if (!p.IsBeingTeleportedNear())
            {
                return;
            }
            Player const& seen = p;
            Motion::PendingChange const* pending = seen.MotionState().Pending().Get(Motion::ChangeType::Teleport);
            Wire::TeleportAck ack;
            ack.counter = pending ? pending->counter : 0;
            ack.time = GameTime::GetGameTimeMS();
            ack.guid = p.GetObjectGuid().GetRawValue();
            WorldPacket packet(CMSG_MOVE_TELEPORT_ACK, 16);
            Wire::EncodeTeleportAck(packet, ack);
            packet.rpos(0);
            packet.ResetBitReader();
            MovementHandlers::HandleMoveTeleportAck(*SessionOf(p), packet);
        }

        std::string Word(float value, bool ok)
        {
            char text[48];
            snprintf(text, sizeof(text), "%s(%.1f)", ok ? "OK" : "BUG", value);
            return text;
        }

        /// Whether `rider` is within a yard of its seat and filed under the cell of its placement. A vehicle at rest is
        /// rewritten only past a yard of drift, so a tenth is allowed on top.
        bool OnSeatInItsCell(Unit* rider, Cell const& cell)
        {
            const float off = OffSeat(rider);
            return off >= 0.0f && off <= 0.1f &&
                   !(cell != Cell(MaNGOS::ComputeCellPair(rider->Where().X(), rider->Where().Y())));
        }

        /// A rider's Where() is within a yard of its seat: at once on a standing Demolisher, while it drives, and on the
        /// turret of a troop transport. `standing=OK|BUG(yards) | driving=OK|BUG(yards) | nested=OK|BUG(yards)`.
        class VehicleRiderPosition : public Scenario
        {
        public:
            VehicleRiderPosition() : Scenario("vehicle-rider-world-position", 4120) {}
            bool UsesPlayer() const override { return true; }

            void Prepare() override
            {
                Creature* v = Spawn(DEMOLISHER, RIDE_X, RIDE_Y, Ground(RIDE_X, RIDE_Y, RIDE_Z), 0.0f);
                Creature* w = Spawn(RIDER_WOLF, RIDE_X + 4.0f, RIDE_Y, Ground(RIDE_X + 4.0f, RIDE_Y, RIDE_Z), 0.0f);
                Creature* hull = Spawn(TRANSPORT, RIDE_X - 60.0f, RIDE_Y, Ground(RIDE_X - 60.0f, RIDE_Y, RIDE_Z), 0.0f);
                if (!v || !w || !hull) { Verdict("standing=INVALID(spawn failed)"); return; }
                Silence(v);
                Silence(w);
                Silence(hull);
                const ObjectGuid gv = v->GetObjectGuid(), gw = w->GetObjectGuid(), gh = hull->GetObjectGuid();
                auto read = std::make_shared<std::string>();

                At(1000, [this, gv, gw, read]()
                {
                    Creature* v = Get(gv); Creature* w = Get(gw); if (!v || !w) { return; }
                    const int seat = FreeSeat(v, w);
                    if (seat < 0) { return; }
                    v->GetVehicleInfo()->Board(w, uint8(seat));
                    const float off = OffSeat(w);
                    *read = "standing=" + Word(off, off >= 0.0f && off <= 0.1f);
                });
                At(2000, [this, gv]()
                {
                    Creature* v = Get(gv); if (!v) { return; }
                    v->GetMotionMaster()->MovePoint(1, RIDE_X + 80.0f, RIDE_Y, Ground(RIDE_X + 80.0f, RIDE_Y, RIDE_Z));
                });
                // Four reads on the way: each counts only if the vehicle has moved since the one before.
                auto driving = std::make_shared<std::pair<float, int> >(0.0f, 0);    // worst offset, reads that count
                auto lastX = std::make_shared<float>(RIDE_X);
                for (uint32 ms = 2600; ms <= 4400; ms += 600)
                {
                    At(ms, [this, gv, gw, driving, lastX]()
                    {
                        Creature* v = Get(gv); Creature* w = Get(gw); if (!v || !w) { return; }
                        if (v->Where().X() - *lastX > 1.0f)
                        {
                            const float off = OffSeat(w);
                            driving->first = std::max(driving->first, off < 0.0f ? 100.0f : off);
                            ++driving->second;
                        }
                        *lastX = v->Where().X();
                    });
                }
                At(11000, [this, gv, gw, read, driving]()
                {
                    Creature* v = Get(gv); Creature* w = Get(gw); if (!v || !w || read->empty()) { return; }
                    *read += std::string(" | driving=") + (driving->second >= 2 ?
                        Word(driving->first, driving->first <= 0.1f) : "INVALID(not read on the move)");
                    v->GetVehicleInfo()->UnBoard(w, false);
                });
                At(11500, [this, gh, read]()
                {
                    Creature* hull = Get(gh);
                    Unit* turret = hull && hull->IsVehicle() ? hull->GetVehicleInfo()->GetPassenger(1) : NULL;
                    Unit* rider = turret && turret->IsVehicle() ? turret->GetVehicleInfo()->GetPassenger(0) : NULL;
                    if (read->empty()) { Verdict("standing=INVALID(no seat)"); return; }
                    if (!rider) { Verdict(*read + " | nested=INVALID(no rider on a turret on the transport)"); return; }
                    const float off = OffSeat(rider);
                    Verdict(*read + " | nested=" + Word(off, off >= 0.0f && off <= 0.1f));
                });
            }
        };

        /// A creature and a player board a Demolisher, which is then moved 70 yd, over cell edges. Standing and after the
        /// move, each rider's grid cell is the one of its placement and it is on its seat:
        /// `creature=OK|BUG(yards) | player=OK|BUG(yards)`, the yards read after the move.
        class VehicleRiderCell : public Scenario
        {
        public:
            VehicleRiderCell() : Scenario("vehicle-rider-cell", 4121) {}
            bool UsesPlayer() const override { return true; }

            void Prepare() override
            {
                Creature* v = Spawn(DEMOLISHER, RIDE_X, RIDE_Y, Ground(RIDE_X, RIDE_Y, RIDE_Z), 0.0f);
                Creature* w = Spawn(RIDER_WOLF, RIDE_X + 4.0f, RIDE_Y, Ground(RIDE_X + 4.0f, RIDE_Y, RIDE_Z), 0.0f);
                Player* p = SpawnPlayer(RIDE_X, RIDE_Y + 4.0f, Ground(RIDE_X, RIDE_Y + 4.0f, RIDE_Z), 0.0f);
                if (!v || !w || !p) { Verdict("creature=INVALID(spawn failed)"); return; }
                Silence(v);
                Silence(w);
                const ObjectGuid gv = v->GetObjectGuid(), gw = w->GetObjectGuid(), gp = p->GetObjectGuid();
                auto standing = std::make_shared<std::pair<bool, bool> >(false, false);

                At(1000, [this, gv, gw, gp]()
                {
                    Creature* v = Get(gv); Creature* w = Get(gw); Player* p = GetMap()->GetPlayer(gp);
                    if (!v || !w || !p) { return; }
                    Unit* const riders[2] = { w, p };
                    for (Unit* rider : riders)
                    {
                        const int seat = FreeSeat(v, rider);
                        if (seat >= 0) { v->GetVehicleInfo()->Board(rider, uint8(seat)); }
                    }
                });
                At(1800, [this, gw, gp, standing]()
                {
                    Creature* w = Get(gw); Player* p = GetMap()->GetPlayer(gp);
                    if (!w || !p) { return; }
                    standing->first = OnSeatInItsCell(w, w->GetCurrentCell());
                    standing->second = OnSeatInItsCell(p, p->GetCurrentCell());
                });
                At(2000, [this, gv]()
                {
                    if (Creature* v = Get(gv)) { v->NearTeleportTo(RIDE_X - 70.0f, RIDE_Y, Ground(RIDE_X - 70.0f, RIDE_Y, RIDE_Z), 1.5f); }
                });
                At(3500, [this, gv, gw, gp, standing]()
                {
                    Creature* v = Get(gv); Creature* w = Get(gw); Player* p = GetMap()->GetPlayer(gp);
                    if (!v || !w || !p || !w->IsBoarded() || !p->IsBoarded()) { Verdict("creature=INVALID(not aboard)"); return; }
                    const float offW = OffSeat(w), offP = OffSeat(p);
                    Verdict("creature=" + Word(offW, standing->first && OnSeatInItsCell(w, w->GetCurrentCell())) +
                            " | player=" + Word(offP, standing->second && OnSeatInItsCell(p, p->GetCurrentCell())));
                    v->GetVehicleInfo()->UnBoard(w, false);
                    v->GetVehicleInfo()->UnBoard(p, false);
                });
            }
        };

        /// A wolf 30 yd from a Demolisher is told to chase the rider seated on it, and runs to the vehicle:
        /// `chase=OK|BUG(yards)`, its distance to the Demolisher after 6 s, OK within 10 yd. It says nothing about
        /// whether an AI may attack a rider.
        class VehicleChaseSeated : public Scenario
        {
        public:
            VehicleChaseSeated() : Scenario("vehicle-chase-seated-target", 4122) {}
            bool UsesPlayer() const override { return true; }

            void Prepare() override
            {
                Creature* v = Spawn(DEMOLISHER, RIDE_X, RIDE_Y, Ground(RIDE_X, RIDE_Y, RIDE_Z), 0.0f);
                Creature* w = Spawn(RIDER_WOLF, RIDE_X + 4.0f, RIDE_Y, Ground(RIDE_X + 4.0f, RIDE_Y, RIDE_Z), 0.0f);
                Creature* c = Spawn(RIDER_WOLF, RIDE_X - 30.0f, RIDE_Y, Ground(RIDE_X - 30.0f, RIDE_Y, RIDE_Z), 0.0f);
                if (!v || !w || !c) { Verdict("chase=INVALID(spawn failed)"); return; }
                Silence(v);
                Silence(w);
                Silence(c);
                const ObjectGuid gv = v->GetObjectGuid(), gw = w->GetObjectGuid(), gc = c->GetObjectGuid();

                At(1000, [this, gv, gw]()
                {
                    Creature* v = Get(gv); Creature* w = Get(gw); if (!v || !w) { return; }
                    const int seat = FreeSeat(v, w);
                    if (seat >= 0) { v->GetVehicleInfo()->Board(w, uint8(seat)); }
                });
                At(2000, [this, gw, gc]()
                {
                    Creature* w = Get(gw); Creature* c = Get(gc); if (!w || !c) { return; }
                    c->Combat().Attack(w, false);        // a chase holds unless its target is its victim
                    c->Combat().AddThreat(w, 1000.0f);
                    c->GetMotionMaster()->MoveChase(w);
                });
                At(8000, [this, gv, gw, gc]()
                {
                    Creature* v = Get(gv); Creature* w = Get(gw); Creature* c = Get(gc);
                    if (!v || !w || !c || !w->IsBoarded()) { Verdict("chase=INVALID(not aboard)"); return; }
                    const float away = Flat(c->Where(), v->Where().X(), v->Where().Y());
                    Verdict("chase=" + Word(away, away <= 10.0f));
                    v->GetVehicleInfo()->UnBoard(w, false);
                });
            }
        };

        /// A Demolisher loses its vehicle id, a second one is despawned, and a rider is despawned from a third, each with
        /// a rider seated by the ride spell and one boarded without it: `seatsGone=OK|BUG | despawned=OK|BUG |
        /// riderGone=OK|BUG`. OK when the riders are off, in the world, filed under the cells of their placements, and
        /// the despawned rider's seat is free.
        class VehicleUnboardAll : public Scenario
        {
        public:
            VehicleUnboardAll() : Scenario("vehicle-unboard-all", 4124) {}
            bool UsesPlayer() const override { return true; }

            void Prepare() override
            {
                struct Crew { ObjectGuid vehicle, aura, direct; };
                auto crews = std::make_shared<std::vector<Crew> >();
                for (int i = 0; i < 3; ++i)
                {
                    const float x = RIDE_X - 25.0f * i;
                    Creature* v = Spawn(DEMOLISHER, x, RIDE_Y, Ground(x, RIDE_Y, RIDE_Z), 0.0f);
                    Creature* a = Spawn(RIDER_WOLF, x + 4.0f, RIDE_Y, Ground(x + 4.0f, RIDE_Y, RIDE_Z), 0.0f);
                    Creature* d = Spawn(RIDER_WOLF, x, RIDE_Y + 4.0f, Ground(x, RIDE_Y + 4.0f, RIDE_Z), 0.0f);
                    if (!v || !a || !d) { Verdict("seatsGone=INVALID(spawn failed)"); return; }
                    Silence(v);
                    Silence(a);
                    Silence(d);
                    crews->push_back({ v->GetObjectGuid(), a->GetObjectGuid(), d->GetObjectGuid() });
                }
                auto read = std::make_shared<std::string>();
                auto freed = std::make_shared<int>(-1);

                At(1000, [this, crews, freed, read]()
                {
                    for (size_t i = 0; i < crews->size(); ++i)
                    {
                        Creature* v = Get((*crews)[i].vehicle); Creature* a = Get((*crews)[i].aura);
                        Creature* d = Get((*crews)[i].direct);
                        if (!v || !a || !d) { return; }
                        RideBySpell(a, v);
                        const int seat = FreeSeat(v, d);
                        if (seat >= 0) { v->GetVehicleInfo()->Board(d, uint8(seat)); }
                        if (i == 2) { *freed = seat; }
                        if (!a->IsBoarded() || !d->IsBoarded()) { *read = "seatsGone=INVALID(not aboard)"; }
                    }
                });
                At(2000, [this, crews]()
                {
                    if (Creature* v = Get((*crews)[0].vehicle)) { v->SetVehicleId(0, 0); }
                    if (Creature* v = Get((*crews)[1].vehicle)) { static_cast<TemporarySummon*>(v)->UnSummon(); }
                    if (Creature* d = Get((*crews)[2].direct)) { static_cast<TemporarySummon*>(d)->UnSummon(); }
                });
                At(3000, [this, crews, freed, read]()
                {
                    if (!read->empty()) { Verdict(*read); return; }
                    bool off[2];
                    for (int i = 0; i < 2; ++i)
                    {
                        off[i] = Ashore(Get((*crews)[i].aura)) && Ashore(Get((*crews)[i].direct));
                    }
                    Creature* v = Get((*crews)[2].vehicle);
                    const bool seatFree = v && *freed >= 0 && !v->GetVehicleInfo()->GetPassenger(uint8(*freed));
                    Verdict(std::string("seatsGone=") + (off[0] ? "OK" : "BUG") + " | despawned=" + (off[1] ? "OK" : "BUG") +
                            " | riderGone=" + (seatFree ? "OK" : "BUG"));
                });
            }

        private:
            static bool Ashore(Creature* c)
            {
                return c && c->IsInWorld() && !c->IsBoarded() &&
                       !(c->GetCurrentCell() != Cell(MaNGOS::ComputeCellPair(c->Where().X(), c->Where().Y())));
            }
        };

        /// Two wolves in turn leave seat 2 of a Demolisher facing east, a seat without an offset. The first is set down
        /// 2 yd behind the middle and 2 to the right, and so is the second, the first still standing there: a seat's side
        /// does not change. Both reach the floor though the vehicle is held 3 yd above it:
        /// `first=OK|BUG(yards) floor=OK|BUG(yards) | second=... floor=...`, how far each exit spline ends from that
        /// spot, and above the floor.
        class VehicleExitBeside : public Scenario
        {
        public:
            VehicleExitBeside() : Scenario("vehicle-exit-beside-the-seat", 4123) {}
            bool UsesPlayer() const override { return true; }

            void Prepare() override
            {
                Creature* v = Spawn(DEMOLISHER, RIDE_X, RIDE_Y, Ground(RIDE_X, RIDE_Y, RIDE_Z) + 3.0f, 0.0f);
                Creature* a = Spawn(RIDER_WOLF, RIDE_X + 4.0f, RIDE_Y, Ground(RIDE_X + 4.0f, RIDE_Y, RIDE_Z), 0.0f);
                Creature* b = Spawn(RIDER_WOLF, RIDE_X - 6.0f, RIDE_Y, Ground(RIDE_X - 6.0f, RIDE_Y, RIDE_Z), 0.0f);
                if (!v || !a || !b) { Verdict("first=INVALID(spawn failed)"); return; }
                for (Creature* c : { v, a, b })
                {
                    Silence(c);
                    Park(c);
                }
                const ObjectGuid gv = v->GetObjectGuid(), ga = a->GetObjectGuid(), gb = b->GetObjectGuid();
                auto seat = std::make_shared<int>(-1);
                auto read = std::make_shared<std::string>();

                At(1000, [this, gv, ga, seat]()
                {
                    Creature* v = Get(gv); Creature* a = Get(ga); if (!v || !a) { return; }
                    *seat = FreeSeat(v, a);
                    if (*seat >= 0) { v->GetVehicleInfo()->Board(a, uint8(*seat)); }
                });
                // the walk to the seat takes seconds: the seat is read once it is over
                At(7000, [this, gv, ga, read]()
                {
                    Creature* v = Get(gv); Creature* a = Get(ga); if (!v || !a || !Seated(a)) { return; }
                    *read = "first=" + LeaveTo(v, a);
                });
                At(9000, [this, gv, gb, seat]()
                {
                    Creature* v = Get(gv); Creature* b = Get(gb); if (!v || !b || *seat < 0) { return; }
                    v->GetVehicleInfo()->Board(b, uint8(*seat));
                });
                At(16000, [this, gv, gb, read]()
                {
                    Creature* v = Get(gv); Creature* b = Get(gb);
                    if (!v || !b || !Seated(b) || read->empty()) { Verdict("first=INVALID(not aboard)"); return; }
                    Verdict(*read + " | second=" + LeaveTo(v, b));
                });
            }

        private:
            static bool Seated(Creature* c)
            {
                return c->IsBoarded() && c->movespline->Finalized();
            }

            /// Unboards `rider` and reads where its exit spline ends against the point 2 yd behind the vehicle and 2 to
            /// its right, on the floor under the vehicle.
            std::string LeaveTo(Creature* v, Creature* rider)
            {
                const float x = v->Where().X() - 2.0f, y = v->Where().Y() - 2.0f, z = v->Where().Z();
                v->GetVehicleInfo()->UnBoard(rider, false);
                auto const end = rider->movespline->FinalDestination();
                const float dx = end.x - x, dy = end.y - y;
                const float off = std::sqrt(dx * dx + dy * dy);
                const float above = end.z - Ground(end.x, end.y, z);
                Log("exit: vehicle %.2f %.2f facing %.2f, wanted %.2f %.2f, end %.2f %.2f", v->Where().X(), v->Where().Y(),
                    v->Where().Facing(), x, y, end.x, end.y);
                return Word(off, off <= 0.2f) + " floor=" + Word(above, std::fabs(above) <= 0.3f);
            }
        };

        const uint32 CARAVAN_MAMMOTH = 32212;  ///< seats 1 and 2 without an offset, nobody on them when spawned

        /// Two wolves leave seats 1 and 2 of a turned mammoth at once: the one from seat 1 is set down 2 yd behind the
        /// middle and 2 to the left, the one from seat 2 as far behind and to the right:
        /// `left=OK|BUG(yards) | right=OK|BUG(yards)`, how far each exit spline ends from that spot. Held `up` yards
        /// above the floor, farther than an exit looks for one, both keep the mammoth's height: each word is then OK
        /// only if its spline also ends within 0.3 yd of that height.
        class VehicleExitBehind : public Scenario
        {
        public:
            VehicleExitBehind(char const* name, int order, float up) : Scenario(name, order), m_up(up) {}
            bool UsesPlayer() const override { return true; }

            void Prepare() override
            {
                Creature* v = Spawn(CARAVAN_MAMMOTH, RIDE_X, RIDE_Y, Ground(RIDE_X, RIDE_Y, RIDE_Z) + m_up, 2.3f);
                Creature* a = Spawn(RIDER_WOLF, RIDE_X + 8.0f, RIDE_Y, Ground(RIDE_X + 8.0f, RIDE_Y, RIDE_Z), 0.0f);
                Creature* b = Spawn(RIDER_WOLF, RIDE_X - 8.0f, RIDE_Y, Ground(RIDE_X - 8.0f, RIDE_Y, RIDE_Z), 0.0f);
                if (!v || !a || !b) { Verdict("left=INVALID(spawn failed)"); return; }
                for (Creature* c : { v, a, b })
                {
                    Silence(c);
                    Park(c);
                }
                const ObjectGuid gv = v->GetObjectGuid(), ga = a->GetObjectGuid(), gb = b->GetObjectGuid();

                At(1000, [this, gv, ga, gb]()
                {
                    Creature* v = Get(gv); Creature* a = Get(ga); Creature* b = Get(gb);
                    if (!v || !a || !b || !v->IsVehicle()) { return; }
                    v->GetVehicleInfo()->Board(a, 1);
                    v->GetVehicleInfo()->Board(b, 2);
                });
                At(7000, [this, gv, ga, gb]()
                {
                    Creature* v = Get(gv); Creature* a = Get(ga); Creature* b = Get(gb);
                    if (!v || !a || !b || !a->IsBoarded() || !b->IsBoarded() ||
                        a->GetTransportInfo()->GetTransportSeat() != 1 || b->GetTransportInfo()->GetTransportSeat() != 2)
                    {
                        Verdict("left=INVALID(not aboard)");
                        return;
                    }
                    const std::string left = LeaveTo(v, a, 1.0f);
                    Verdict("left=" + left + " | right=" + LeaveTo(v, b, -1.0f));
                });
            }

        private:
            /// Unboards `rider`; `side` 1 for the vehicle's left, -1 for its right.
            std::string LeaveTo(Creature* v, Creature* rider, float side)
            {
                const float facing = v->Where().Facing();
                const float fx = std::cos(facing), fy = std::sin(facing);
                const float x = v->Where().X() - 2.0f * fx - 2.0f * side * fy;
                const float y = v->Where().Y() - 2.0f * fy + 2.0f * side * fx;
                v->GetVehicleInfo()->UnBoard(rider, false);
                auto const end = rider->movespline->FinalDestination();
                const float dx = end.x - x, dy = end.y - y;
                const float off = std::sqrt(dx * dx + dy * dy);
                const bool height = m_up <= 0.0f || std::fabs(end.z - v->Where().Z()) <= 0.3f;
                Log("exit: wanted %.2f %.2f, end %.2f %.2f %.2f, vehicle height %.2f", x, y, end.x, end.y, end.z,
                    v->Where().Z());
                return Word(off, off <= 0.2f && height);
            }

            float m_up;
        };

        /// Two wolves ride a Demolisher by the ride spell, one dies, then the other leaves: `rides=OK|BUG | other=OK|BUG
        /// | gone=OK|BUG`. rides: each carries the ride's own aura; other: the second stays aboard when the first dies;
        /// gone: neither keeps the aura once off.
        class VehicleRideAura : public Scenario
        {
        public:
            VehicleRideAura() : Scenario("vehicle-ride-aura", 4125) {}
            bool UsesPlayer() const override { return true; }

            void Prepare() override
            {
                Creature* v = Spawn(DEMOLISHER, RIDE_X, RIDE_Y, Ground(RIDE_X, RIDE_Y, RIDE_Z), 0.0f);
                Creature* a = Spawn(RIDER_WOLF, RIDE_X + 4.0f, RIDE_Y, Ground(RIDE_X + 4.0f, RIDE_Y, RIDE_Z), 0.0f);
                Creature* b = Spawn(RIDER_WOLF, RIDE_X - 4.0f, RIDE_Y, Ground(RIDE_X - 4.0f, RIDE_Y, RIDE_Z), 0.0f);
                if (!v || !a || !b) { Verdict("rides=INVALID(spawn failed)"); return; }
                Silence(v);
                Silence(a);
                Silence(b);
                const ObjectGuid gv = v->GetObjectGuid(), ga = a->GetObjectGuid(), gb = b->GetObjectGuid();
                auto read = std::make_shared<std::string>();

                At(1000, [this, gv, ga, gb]()
                {
                    Creature* v = Get(gv); Creature* a = Get(ga); Creature* b = Get(gb); if (!v || !a || !b) { return; }
                    RideBySpell(a, v);
                    RideBySpell(b, v);
                });
                At(2000, [this, ga, gb, read]()
                {
                    Creature* a = Get(ga); Creature* b = Get(gb);
                    if (!a || !b || !a->IsBoarded() || !b->IsBoarded()) { return; }
                    const bool both = a->Auras().HasAura(SPELL_RIDE_VEHICLE_HARDCODED) &&
                                      b->Auras().HasAura(SPELL_RIDE_VEHICLE_HARDCODED);
                    *read = std::string("rides=") + (both ? "OK" : "BUG");
                    a->Combat().DealDamage(a, a->GetHealth(), NULL, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, NULL, false);
                });
                At(3000, [this, gv, ga, gb, read]()
                {
                    Creature* v = Get(gv); Creature* a = Get(ga); Creature* b = Get(gb);
                    if (!v || !a || !b || read->empty()) { Verdict("rides=INVALID(not aboard)"); return; }
                    const bool stays = b->IsBoarded();
                    v->Auras().RemoveSpellsCausingAura(SPELL_AURA_CONTROL_VEHICLE, gb);
                    const bool gone = !a->IsBoarded() && !b->IsBoarded() &&
                                      !a->Auras().HasAura(SPELL_RIDE_VEHICLE_HARDCODED) &&
                                      !b->Auras().HasAura(SPELL_RIDE_VEHICLE_HARDCODED);
                    Verdict(*read + " | other=" + (stays ? "OK" : "BUG") + " | gone=" + (gone ? "OK" : "BUG"));
                });
            }
        };

        const float EDGE_X = -3200.0f;     ///< a grid border: east of it is one grid, west of it the next

        /// A Demolisher and two wolves, one seated by the ride spell and one boarded without it, and the grid east of
        /// the border is unloaded. `aura=OK|BUG | direct=OK|BUG`: OK when the rider lives on, off its seat, filed
        /// under the cell of its placement outside the unloaded grid.
        class VehicleUnload : public Scenario
        {
        public:
            /// `riderGrid` false: the vehicle stands in the unloaded grid and the riders' spawn points do not. True:
            /// the riders stand in it, and the vehicle has just moved out.
            VehicleUnload(char const* name, int order, bool riderGrid) : Scenario(name, order), m_riderGrid(riderGrid) {}
            bool UsesPlayer() const override { return true; }

            void Prepare() override
            {
                const float east = EDGE_X + 30.0f, west = EDGE_X - 30.0f;
                const float riderX = m_riderGrid ? east : west;
                Load(west, RIDE_Y);     // an inactive vehicle cannot be teleported into a grid that is not loaded
                Creature* v = Spawn(DEMOLISHER, east, RIDE_Y, Ground(east, RIDE_Y, RIDE_Z), 0.0f);
                Creature* a = Spawn(RIDER_WOLF, riderX, RIDE_Y + 5.0f, Ground(riderX, RIDE_Y + 5.0f, RIDE_Z), 0.0f);
                Creature* d = Spawn(RIDER_WOLF, riderX, RIDE_Y - 5.0f, Ground(riderX, RIDE_Y - 5.0f, RIDE_Z), 0.0f);
                if (!v || !a || !d) { Verdict("aura=INVALID(spawn failed)"); return; }
                Silence(v);
                Silence(a);
                Silence(d);
                const ObjectGuid gv = v->GetObjectGuid(), ga = a->GetObjectGuid(), gd = d->GetObjectGuid();

                At(1000, [this, gv, ga, gd]()
                {
                    Creature* v = Get(gv); Creature* a = Get(ga); Creature* d = Get(gd); if (!v || !a || !d) { return; }
                    RideBySpell(a, v);
                    const int seat = FreeSeat(v, d);
                    if (seat >= 0) { v->GetVehicleInfo()->Board(d, uint8(seat)); }
                });
                At(2000, [this, gv, ga, gd, west]()
                {
                    Creature* v = Get(gv); Creature* a = Get(ga); Creature* d = Get(gd);
                    if (!v || !a || !d || !a->IsBoarded() || !d->IsBoarded()) { Verdict("aura=INVALID(not aboard)"); return; }
                    // harness actors are active anchors, which the unloader does not expect to delete
                    v->SetActiveObjectState(false);
                    a->SetActiveObjectState(false);
                    d->SetActiveObjectState(false);
                    if (m_riderGrid)
                    {
                        // no map update between this and the unload: the riders are still filed east
                        v->NearTeleportTo(west, RIDE_Y, Ground(west, RIDE_Y, RIDE_Z), 0.0f);
                    }
                    const Cell gone(MaNGOS::ComputeCellPair(EDGE_X + 30.0f, RIDE_Y));
                    GetMap()->UnloadGrid(gone.GridX(), gone.GridY(), true);
                    Verdict("aura=" + Out(Get(ga), gone) + " | direct=" + Out(Get(gd), gone));
                });
            }

        private:
            static std::string Out(Creature* c, Cell const& gone)
            {
                return c && c->IsInWorld() && !c->IsBoarded() && c->GetCurrentCell().DiffGrid(gone) &&
                       !(c->GetCurrentCell() != Cell(MaNGOS::ComputeCellPair(c->Where().X(), c->Where().Y()))) ? "OK" : "BUG";
            }

            bool m_riderGrid;
        };

        /// A wolf and a player seated on two Demolishers are teleported on the same map: `creature=OK|BUG(yards) |
        /// player=OK|BUG(yards)`, how far each is from where it was sent 1.5 s later. OK off the seat and within 2 yd.
        class VehicleTeleportSeated : public Scenario
        {
        public:
            VehicleTeleportSeated() : Scenario("vehicle-teleport-while-seated", 4128) {}
            bool UsesPlayer() const override { return true; }

            void Prepare() override
            {
                Creature* v = Spawn(DEMOLISHER, RIDE_X, RIDE_Y, Ground(RIDE_X, RIDE_Y, RIDE_Z), 0.0f);
                Creature* u = Spawn(DEMOLISHER, RIDE_X, RIDE_Y + 15.0f, Ground(RIDE_X, RIDE_Y + 15.0f, RIDE_Z), 0.0f);
                Creature* w = Spawn(RIDER_WOLF, RIDE_X + 4.0f, RIDE_Y, Ground(RIDE_X + 4.0f, RIDE_Y, RIDE_Z), 0.0f);
                Player* p = SpawnPlayer(RIDE_X + 4.0f, RIDE_Y + 15.0f, Ground(RIDE_X, RIDE_Y + 15.0f, RIDE_Z), 0.0f);
                if (!v || !u || !w || !p) { Verdict("creature=INVALID(spawn failed)"); return; }
                Silence(v);
                Silence(u);
                Silence(w);
                const ObjectGuid gv = v->GetObjectGuid(), gu = u->GetObjectGuid(), gw = w->GetObjectGuid(),
                                 gp = p->GetObjectGuid();

                At(1000, [this, gv, gu, gw, gp]()
                {
                    Creature* v = Get(gv); Creature* u = Get(gu); Creature* w = Get(gw); Player* p = GetMap()->GetPlayer(gp);
                    if (!v || !u || !w || !p) { return; }
                    RideBySpell(w, v);
                    RideBySpell(p, u);
                });
                At(2000, [this, gw, gp]()
                {
                    Creature* w = Get(gw); Player* p = GetMap()->GetPlayer(gp);
                    if (!w || !p || !w->IsBoarded() || !p->IsBoarded()) { Verdict("creature=INVALID(not aboard)"); return; }
                    w->NearTeleportTo(RIDE_X + 20.0f, RIDE_Y, Ground(RIDE_X + 20.0f, RIDE_Y, RIDE_Z), 0.0f);
                    p->NearTeleportTo(RIDE_X + 8.0f, RIDE_Y + 15.0f, Ground(RIDE_X + 8.0f, RIDE_Y + 15.0f, RIDE_Z), 0.0f);
                    LandTeleport(*p);
                });
                At(3500, [this, gw, gp]()
                {
                    Creature* w = Get(gw); Player* p = GetMap()->GetPlayer(gp);
                    if (!w || !p) { Verdict("creature=INVALID(gone)"); return; }
                    const float offW = Flat(w->Where(), RIDE_X + 20.0f, RIDE_Y);
                    const float offP = Flat(p->Where(), RIDE_X + 8.0f, RIDE_Y + 15.0f);
                    Verdict("creature=" + Word(offW, !w->IsBoarded() && offW <= 2.0f) +
                            " | player=" + Word(offP, !p->IsBoarded() && offP <= 2.0f));
                });
            }
        };

        /// A player leaves the map while seated, as a logout or a far teleport takes him off it, once by the ride spell
        /// and once boarded without it: `aura=OK|BUG | direct=OK|BUG`, OK when he is off and the seat is free.
        class VehicleLeaveMap : public Scenario
        {
        public:
            VehicleLeaveMap() : Scenario("vehicle-leave-map-while-seated", 4129) {}
            bool UsesPlayer() const override { return true; }

            void Prepare() override
            {
                Creature* v = Spawn(DEMOLISHER, RIDE_X, RIDE_Y, Ground(RIDE_X, RIDE_Y, RIDE_Z), 0.0f);
                Player* p = SpawnPlayer(RIDE_X + 4.0f, RIDE_Y, Ground(RIDE_X + 4.0f, RIDE_Y, RIDE_Z), 0.0f);
                if (!v || !p) { Verdict("aura=INVALID(spawn failed)"); return; }
                Silence(v);
                const ObjectGuid gv = v->GetObjectGuid(), gp = p->GetObjectGuid();
                auto read = std::make_shared<std::string>();

                At(1000, [this, gv, gp]()
                {
                    Creature* v = Get(gv); Player* p = GetMap()->GetPlayer(gp);
                    if (v && p) { RideBySpell(p, v); }
                });
                At(2000, [this, gv, gp, read]()
                {
                    Creature* v = Get(gv); Player* p = GetMap()->GetPlayer(gp);
                    if (!v || !p || !p->IsBoarded()) { Verdict("aura=INVALID(not aboard)"); return; }
                    *read = "aura=" + LeaveAndReturn(v, p);
                });
                At(3000, [this, gv, gp]()
                {
                    Creature* v = Get(gv); Player* p = GetMap()->GetPlayer(gp); if (!v || !p) { return; }
                    const int seat = FreeSeat(v, p);
                    if (seat >= 0) { v->GetVehicleInfo()->Board(p, uint8(seat)); }
                });
                At(4000, [this, gv, gp, read]()
                {
                    Creature* v = Get(gv); Player* p = GetMap()->GetPlayer(gp);
                    if (!v || !p || !p->IsBoarded()) { Verdict(*read + " | direct=INVALID(not aboard)"); return; }
                    Verdict(*read + " | direct=" + LeaveAndReturn(v, p));
                });
            }

        private:
            std::string LeaveAndReturn(Creature* v, Player* p)
            {
                const uint8 seat = p->GetTransportInfo()->GetTransportSeat();
                Map* map = GetMap();
                map->Remove(p, false);
                const bool off = !p->IsBoarded() && !v->GetVehicleInfo()->GetPassenger(seat);
                map->Add(p);
                return off ? "OK" : "BUG";
            }
        };

        /// The ride aura is put on a Demolisher whose seats are all taken, as when the last seat goes between the cast
        /// check and the effect: `aura=OK|BUG`, OK when the vehicle no longer carries it.
        class VehicleRideRefused : public Scenario
        {
        public:
            VehicleRideRefused() : Scenario("vehicle-ride-refused", 4130) {}
            bool UsesPlayer() const override { return true; }

            void Prepare() override
            {
                Creature* v = Spawn(DEMOLISHER, RIDE_X, RIDE_Y, Ground(RIDE_X, RIDE_Y, RIDE_Z), 0.0f);
                if (!v) { Verdict("aura=INVALID(spawn failed)"); return; }
                Silence(v);
                std::vector<ObjectGuid> wolves;
                for (int i = 0; i < 9; ++i)
                {
                    const float x = RIDE_X - 8.0f + 2.0f * i;
                    Creature* w = Spawn(RIDER_WOLF, x, RIDE_Y + 6.0f, Ground(x, RIDE_Y + 6.0f, RIDE_Z), 0.0f);
                    if (!w) { Verdict("aura=INVALID(spawn failed)"); return; }
                    Silence(w);
                    wolves.push_back(w->GetObjectGuid());
                }
                const ObjectGuid gv = v->GetObjectGuid();

                At(1000, [this, gv, wolves]()
                {
                    Creature* v = Get(gv); if (!v) { return; }
                    Creature* late = NULL;
                    for (ObjectGuid const& guid : wolves)
                    {
                        Creature* w = Get(guid); if (!w) { continue; }
                        const int seat = FreeSeat(v, w);
                        if (seat < 0) { late = w; break; }
                        v->GetVehicleInfo()->Board(w, uint8(seat));
                    }
                    SpellEntry const* ride = sSpellStore.LookupEntry(SPELL_RIDE_VEHICLE_HARDCODED);
                    if (!late || !ride) { Verdict("aura=INVALID(seats not filled)"); return; }
                    SpellAuraHolder* holder = CreateSpellAuraHolder(ride, v, late);
                    int32 seat = 1;
                    holder->AddAura(CreateAura(ride, EFFECT_INDEX_0, &seat, holder, v, late), EFFECT_INDEX_0);
                    v->Auras().AddSpellAuraHolder(holder);
                    Verdict(std::string("aura=") + (v->Auras().HasAura(SPELL_RIDE_VEHICLE_HARDCODED) ? "BUG" : "OK"));
                });
            }
        };
    }

    void RegisterVehicleRiderScenarios(Runner& r)
    {
        r.Register(new VehicleRiderPosition());
        r.Register(new VehicleRiderCell());
        r.Register(new VehicleChaseSeated());
        r.Register(new VehicleExitBeside());
        r.Register(new VehicleUnboardAll());
        r.Register(new VehicleRideAura());
        r.Register(new VehicleUnload("vehicle-unload-vehicle-grid", 4126, false));
        r.Register(new VehicleUnload("vehicle-unload-rider-grid", 4127, true));
        r.Register(new VehicleTeleportSeated());
        r.Register(new VehicleLeaveMap());
        r.Register(new VehicleRideRefused());
        r.Register(new VehicleExitBehind("vehicle-exit-behind-the-middle", 4161, 0.0f));
        r.Register(new VehicleExitBehind("vehicle-exit-high-keeps-height", 4162, 20.0f));
    }
}
