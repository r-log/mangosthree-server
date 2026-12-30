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
#include "maps/Map.h"
#include "movement/MoveSpline.h"

#include <cmath>
#include <cstdio>
#include <memory>
#include <string>
#include <utility>
#include <vector>

// Where a rider is: its world position and grid cell while it sits, what an outsider chases, and how it leaves.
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
            return off >= 0.0f && off <= 1.1f &&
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
                    *read = "standing=" + Word(off, off >= 0.0f && off <= 1.1f);
                });
                At(2000, [this, gv]()
                {
                    Creature* v = Get(gv); if (!v) { return; }
                    v->GetMotionMaster()->MovePoint(1, RIDE_X + 30.0f, RIDE_Y, Ground(RIDE_X + 30.0f, RIDE_Y, RIDE_Z));
                });
                At(11000, [this, gv, gw, read]()
                {
                    Creature* v = Get(gv); Creature* w = Get(gw); if (!v || !w || read->empty()) { return; }
                    const float off = OffSeat(w);
                    const bool drove = std::fabs(v->Where().X() - RIDE_X) > 5.0f;
                    *read += std::string(" | driving=") + (drove ? Word(off, off >= 0.0f && off <= 1.1f) : "INVALID(did not drive)");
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
                    Verdict(*read + " | nested=" + Word(off, off >= 0.0f && off <= 1.1f));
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

        /// A wolf 30 yd from a Demolisher chases the rider seated on it: `chase=OK|BUG(yards)`, its distance to the
        /// Demolisher after 6 s, OK within 10 yd.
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

        /// Two wolves in turn leave the same seat of a Demolisher facing east. The first is set down a yard to the right
        /// of the seat and the second, the first standing there, a yard to the left: `right=OK|BUG(yards) |
        /// left=OK|BUG(yards)`, how far each exit spline ends from that spot.
        class VehicleExitBeside : public Scenario
        {
        public:
            VehicleExitBeside() : Scenario("vehicle-exit-beside-the-seat", 4123) {}
            bool UsesPlayer() const override { return true; }

            void Prepare() override
            {
                Creature* v = Spawn(DEMOLISHER, RIDE_X, RIDE_Y, Ground(RIDE_X, RIDE_Y, RIDE_Z), 0.0f);
                Creature* a = Spawn(RIDER_WOLF, RIDE_X + 4.0f, RIDE_Y, Ground(RIDE_X + 4.0f, RIDE_Y, RIDE_Z), 0.0f);
                Creature* b = Spawn(RIDER_WOLF, RIDE_X - 6.0f, RIDE_Y, Ground(RIDE_X - 6.0f, RIDE_Y, RIDE_Z), 0.0f);
                if (!v || !a || !b) { Verdict("right=INVALID(spawn failed)"); return; }
                Silence(v);
                for (Creature* c : { a, b })
                {
                    Silence(c);
                    c->SetDefaultMovementType(CREATURE_MOVEMENT_IDLE);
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
                At(2500, [this, gv, ga, read]()
                {
                    Creature* v = Get(gv); Creature* a = Get(ga); if (!v || !a || !a->IsBoarded()) { return; }
                    *read = "right=" + LeaveTo(v, a, -1.0f);
                });
                At(4000, [this, gv, gb, seat]()
                {
                    Creature* v = Get(gv); Creature* b = Get(gb); if (!v || !b || *seat < 0) { return; }
                    v->GetVehicleInfo()->Board(b, uint8(*seat));
                });
                At(5500, [this, gv, gb, read]()
                {
                    Creature* v = Get(gv); Creature* b = Get(gb);
                    if (!v || !b || !b->IsBoarded() || read->empty()) { Verdict("right=INVALID(not aboard)"); return; }
                    Verdict(*read + " | left=" + LeaveTo(v, b, 1.0f));
                });
            }

        private:
            /// Unboards `rider` and reads where its exit spline ends against the point a yard from its seat along the
            /// vehicle's y axis, `side` -1 for its right.
            static std::string LeaveTo(Creature* v, Creature* rider, float side)
            {
                Geometry::Placement const seat = rider->GetTransportInfo()->Seat();
                float x, y, z, o;
                v->GetVehicleInfo()->CalculateGlobalPositionOf(seat.X(), seat.Y(), seat.Z(), seat.Facing(), x, y, z, o);
                v->GetVehicleInfo()->UnBoard(rider, false);
                auto const end = rider->movespline->FinalDestination();
                const float dx = end.x - x, dy = end.y - (y + side);
                const float off = std::sqrt(dx * dx + dy * dy);
                return Word(off, off <= 0.2f);
            }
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
    }

    void RegisterVehicleRiderScenarios(Runner& r)
    {
        r.Register(new VehicleRiderPosition());
        r.Register(new VehicleRiderCell());
        r.Register(new VehicleChaseSeated());
        r.Register(new VehicleExitBeside());
        r.Register(new VehicleUnboardAll());
        r.Register(new VehicleRideAura());
    }
}
