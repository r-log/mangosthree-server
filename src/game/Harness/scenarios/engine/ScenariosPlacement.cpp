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
#include "entities/creature/Creature.h"
#include "entities/creature/Vehicle.h"
#include "data/records/CreatureRecords.h"
#include "entities/motion/MotionMaster.h"
#include "entities/unit/UnitAuras.h"
#include "entities/unit/UnitCombat.h"
#include "maps/Map.h"
#include "movement/MoveSpline.h"

#include <cmath>
#include <cstdio>
#include <memory>
#include <optional>
#include <string>

// Where a creature is: the hover height of its spline and of its respawn, and the centre of an area spell it casts on the move.
namespace Harness
{
    namespace
    {
        const uint32 HOVER_WOLF = 69;
        const float HOVER_HEIGHT = 3.0f;
        const float HOVER_X = -3122.6f, HOVER_Y = -261.3f, HOVER_Z = 46.0f;

        /// A wolf runs 40 yd and casts Arcane Explosion three times on the way. Its verdict is
        /// `centre=OK|BUG (placement behind the spline before and after each cast, in yards)`: OK when a cast that found
        /// the placement kAreaLag or more behind left it within kAreaCaught of the spline.
        class AreaCastCentresOnTheRunner : public Scenario
        {
        public:
            AreaCastCentresOnTheRunner() : Scenario("area-cast-centres-on-the-runner", 3381) {}
            /// No player, but its place is among the player scenarios: the queue refuses one after them that holds none.
            bool UsesPlayer() const override { return true; }

            void Prepare() override
            {
                const uint32 ARCANE_EXPLOSION = 1449;
                const float kAreaLag = 0.7f, kAreaCaught = 0.3f;
                Creature* a = Spawn(HOVER_WOLF, HOVER_X, HOVER_Y, Ground(HOVER_X, HOVER_Y, HOVER_Z), 0.0f);
                if (!a) { Verdict("centre=INVALID(spawn failed)"); return; }
                Silence(a);
                const ObjectGuid g = a->GetObjectGuid();
                struct St { uint32 late = 0, caught = 0; std::string read; };
                auto st = std::make_shared<St>();

                At(500, [this, g]()
                {
                    Creature* c = Get(g); if (!c) { return; }
                    c->GetMotionMaster()->MovePoint(1, HOVER_X - 40.0f, HOVER_Y, Ground(HOVER_X - 40.0f, HOVER_Y, HOVER_Z), true);
                    Log("runs 40 yd west");
                });
                for (uint32 t : { 1000u, 1300u, 1600u })
                {
                    At(t, [this, g, st, ARCANE_EXPLOSION, kAreaLag, kAreaCaught]()
                    {
                        Creature* c = Get(g); if (!c || c->movespline->Finalized()) { return; }
                        const float before = Behind(c);
                        c->CastSpell(c, ARCANE_EXPLOSION, true);
                        const float after = Behind(c);
                        st->late += before >= kAreaLag ? 1 : 0;
                        st->caught += before >= kAreaLag && after <= kAreaCaught ? 1 : 0;
                        char text[48];
                        snprintf(text, sizeof(text), " %.2f>%.2f", before, after);
                        st->read += text;
                        Log("cast %u: the placement %.2f yd behind the spline, %.2f after", ARCANE_EXPLOSION, before, after);
                    });
                }
                At(2000, [this, st]()
                {
                    const char* word = !st->late ? "INVALID" : (st->caught ? "OK" : "BUG");
                    Verdict(std::string("centre=") + word + "(" + st->read + " )");
                });
            }

        private:
            /// The distance from the placement to where the running spline has the creature.
            static float Behind(Creature* c)
            {
                const Movement::Location live = c->movespline->ComputePosition();
                const float dx = live.x - c->Where().X(), dy = live.y - c->Where().Y();
                return std::sqrt(dx * dx + dy * dy);
            }
        };

        /// A Kor'kron troop transport carries its turret, and the turret its infiltrator, who is unboarded. Its verdict is
        /// `exit=OK|BUG(yards)`: the distance from the transport to where his exit spline ends, OK within kExitNear.
        class RiderLeavesANestedVehicle : public Scenario
        {
        public:
            RiderLeavesANestedVehicle() : Scenario("rider-leaves-a-nested-vehicle", 3382) {}
            /// No player, but its place is among the player scenarios: the queue refuses one after them that holds none.
            bool UsesPlayer() const override { return true; }

            void Prepare() override
            {
                const uint32 TRANSPORT = 31881;
                const float kExitNear = 30.0f;
                Creature* hull = Spawn(TRANSPORT, HOVER_X, HOVER_Y, Ground(HOVER_X, HOVER_Y, HOVER_Z), 0.0f);
                if (!hull) { Verdict("exit=INVALID(spawn failed)"); return; }
                Silence(hull);
                const ObjectGuid h = hull->GetObjectGuid();
                At(1500, [this, h, kExitNear]()
                {
                    Creature* hull = Get(h);
                    Unit* turret = hull && hull->IsVehicle() ? hull->GetVehicleInfo()->GetPassenger(1) : NULL;
                    Unit* rider = turret && turret->IsVehicle() ? turret->GetVehicleInfo()->GetPassenger(0) : NULL;
                    if (!rider) { Verdict("exit=INVALID(no rider on a turret on the transport)"); return; }
                    turret->Auras().RemoveSpellsCausingAura(SPELL_AURA_CONTROL_VEHICLE, rider->GetObjectGuid());
                    auto const end = rider->movespline->FinalDestination();
                    const float dx = end.x - hull->Where().X(), dy = end.y - hull->Where().Y();
                    const float off = std::sqrt(dx * dx + dy * dy);
                    char text[48];
                    snprintf(text, sizeof(text), "exit=%s(%.1f)", off <= kExitNear ? "OK" : "BUG", off);
                    Verdict(text);
                });
            }
        };

        /// Onyxia, immune to the root mechanic, casts the root 83302 on herself for a wolf, and then for herself. Her verdict is
        /// `forAnother=OK|BUG(held) | own=OK|BUG(held)`: OK when the first holds nothing and the second roots.
        class MechanicImmuneRootsOnlyItself : public Scenario
        {
        public:
            MechanicImmuneRootsOnlyItself() : Scenario("mechanic-immunity-against-a-cast-for-another", 3383) {}
            /// No player, but its place is among the player scenarios: the queue refuses one after them that holds none.
            bool UsesPlayer() const override { return true; }

            void Prepare() override
            {
                const uint32 ONYXIA = 10184;
                const uint32 ROOT = 83302;
                Creature* boss = Spawn(ONYXIA, HOVER_X, HOVER_Y, Ground(HOVER_X, HOVER_Y, HOVER_Z), 0.0f);
                Creature* other = Spawn(HOVER_WOLF, HOVER_X + 10.0f, HOVER_Y, Ground(HOVER_X + 10.0f, HOVER_Y, HOVER_Z), 0.0f);
                if (!boss || !other) { Verdict("forAnother=INVALID(spawn failed) | own=INVALID(spawn failed)"); return; }
                Silence(boss);
                Silence(other);
                const ObjectGuid b = boss->GetObjectGuid();
                const ObjectGuid o = other->GetObjectGuid();
                auto first = std::make_shared<std::string>("INVALID(not read)");

                At(500, [this, b, o, first, ROOT]()
                {
                    Creature* boss = Get(b); if (!boss) { return; }
                    boss->CastSpell(boss, ROOT, true, NULL, NULL, o);
                    const bool held = boss->Auras().HasAura(ROOT);
                    *first = held ? "BUG(held)" : "OK(refused)";
                    boss->Auras().RemoveAurasDueToSpell(ROOT);
                    Log("cast %u on herself for the wolf: held=%d", ROOT, held ? 1 : 0);
                });
                At(1000, [this, b, first, ROOT]()
                {
                    Creature* boss = Get(b); if (!boss) { return; }
                    boss->CastSpell(boss, ROOT, true);
                    const bool held = boss->Auras().HasAura(ROOT);
                    Verdict("forAnother=" + *first + " | own=" + (held ? "OK(held)" : "BUG(refused)"));
                });
            }
        };

        /// A wolf is given a hover of HOVER_HEIGHT in the world, is sent 20 yd to a point on the ground by a routed move,
        /// and a second one is killed and respawned. Its verdict is
        /// `spline=<the spline's end over the floor under it> | respawn=<the respawned wolf over the floor under it>`,
        /// each OK within half a yard of the hover height, BUG otherwise.
        class HovererStandsAtItsHeight : public Scenario
        {
        public:
            HovererStandsAtItsHeight() : Scenario("hoverer-stands-at-its-height", 3380) {}
            /// No player, but its place is among the player scenarios: the queue refuses one after them that holds none.
            bool UsesPlayer() const override { return true; }

            void Prepare() override
            {
                Creature* mover = Spawn(HOVER_WOLF, HOVER_X, HOVER_Y, Ground(HOVER_X, HOVER_Y, HOVER_Z), 0.0f);
                Creature* faller = Spawn(HOVER_WOLF, HOVER_X, HOVER_Y + 6.0f, Ground(HOVER_X, HOVER_Y + 6.0f, HOVER_Z), 0.0f);
                if (!mover || !faller) { Verdict("spline=INVALID(spawn failed) | respawn=INVALID(spawn failed)"); return; }
                for (Creature* c : { mover, faller })
                {
                    Silence(c);
                    c->SetDefaultMovementType(CREATURE_MOVEMENT_IDLE);
                    c->GetMotionMaster()->Initialize();
                    c->SetFloatValue(UNIT_FIELD_HOVERHEIGHT, HOVER_HEIGHT);
                    c->SetHover(true);
                }
                const ObjectGuid m = mover->GetObjectGuid();
                const ObjectGuid f = faller->GetObjectGuid();
                auto splineRead = std::make_shared<std::string>("INVALID(no leg)");

                At(500, [this, m]()
                {
                    Creature* c = Get(m); if (!c) { return; }
                    c->GetMotionMaster()->MovePoint(1, HOVER_X - 20.0f, HOVER_Y, Ground(HOVER_X - 20.0f, HOVER_Y, HOVER_Z), true);
                    Log("a routed point 20 yd west of the hoverer");
                });
                At(1500, [this, m, splineRead]()
                {
                    Creature* c = Get(m); if (!c || c->movespline->Finalized()) { return; }
                    auto const end = c->movespline->FinalDestination();
                    *splineRead = Over(c, end.x, end.y, end.z);
                });
                At(2000, [this, f]()
                {
                    Creature* c = Get(f); if (!c) { return; }
                    c->Combat().DealDamage(c, c->GetHealth(), NULL, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, NULL, false);
                    Log("killed: alive=%d", c->IsAlive() ? 1 : 0);
                });
                At(3000, [this, f]()
                {
                    if (Creature* c = Get(f)) { c->Respawn(); Log("Respawn() called"); }
                });
                At(4500, [this, f, splineRead]()
                {
                    Creature* c = Get(f);
                    std::string respawn = "INVALID(no respawn)";
                    if (c && c->IsAlive())
                    {
                        respawn = Over(c, c->Where().X(), c->Where().Y(), c->Where().Z());
                    }
                    Verdict("spline=" + *splineRead + " | respawn=" + respawn);
                });
            }

        private:
            /// `OK(h)` or `BUG(h)` for the height h of the point over the floor under it.
            std::string Over(Creature* c, float x, float y, float z) const
            {
                const std::optional<float> floor = c->GetMap()->Floor(c->GetPhaseMask(), x, y, z);
                if (!floor)
                {
                    return "INVALID(no floor)";
                }
                const float height = z - *floor;
                char text[48];
                snprintf(text, sizeof(text), "%s(%.2f)", std::fabs(height - HOVER_HEIGHT) < 0.5f ? "OK" : "BUG", height);
                return text;
            }
        };
    }

    void RegisterPlacementScenarios(Runner& r)
    {
        r.Register(new HovererStandsAtItsHeight());
        r.Register(new AreaCastCentresOnTheRunner());
        r.Register(new RiderLeavesANestedVehicle());
        r.Register(new MechanicImmuneRootsOnlyItself());
    }
}
