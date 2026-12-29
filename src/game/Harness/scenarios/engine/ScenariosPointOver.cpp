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
#include "entities/motion/MotionMaster.h"
#include "entities/unit/UnitCombat.h"
#include "movement/MoveSpline.h"

#include <cstdio>
#include <memory>
#include <string>
#include <vector>

// A move to a point over a chase or a wander: it replaces the running spline without a stop first. A point that is
// itself blocked has its spline cut.
namespace Harness
{
    namespace
    {
        const uint32 POINT_WOLF = 69;
        const uint32 POINT_KOBOLD = 6;
        const float POINT_X = -3134.6f, POINT_Y = -261.3f, POINT_Z = 46.0f;

        /// One wolf chases a kobold, another wanders; each, while its spline runs, is sent to a point, and later to a
        /// second one over the first. Splines are numbered in the order they are made, and a standing wolf's forced stop
        /// before and after each call reads the numbers the call used up: the move's alone over a point, and one more
        /// where a stop is sent first. Its verdict is `chase=OK|BUG(first/second) | wander=OK|BUG(first/second)`: OK when both calls use as many.
        class PointReplacesAMoveWithoutAStop : public Scenario
        {
        public:
            PointReplacesAMoveWithoutAStop() : Scenario("point-replaces-a-move-without-a-stop", 3877) {}
            /// No player, but its place is among the player scenarios: the queue refuses one after them that holds none.
            bool UsesPlayer() const override { return true; }

            void Prepare() override
            {
                Creature* chaser = Spawn(POINT_WOLF, POINT_X, POINT_Y, Ground(POINT_X, POINT_Y, POINT_Z), 0.0f);
                Creature* prey = Spawn(POINT_KOBOLD, POINT_X - 30.0f, POINT_Y, Ground(POINT_X - 30.0f, POINT_Y, POINT_Z), 0.0f);
                Creature* probe = Spawn(POINT_WOLF, POINT_X, POINT_Y - 20.0f, Ground(POINT_X, POINT_Y - 20.0f, POINT_Z), 0.0f);
                Creature* walker = Spawn(POINT_WOLF, POINT_X, POINT_Y + 20.0f, Ground(POINT_X, POINT_Y + 20.0f, POINT_Z), 0.0f);
                if (!chaser || !prey || !walker || !probe) { Verdict("chase=INVALID(spawn failed) | wander=INVALID(spawn failed)"); return; }
                Silence(chaser);
                Silence(prey);
                Silence(walker);
                Silence(probe);
                const ObjectGuid q = probe->GetObjectGuid();
                const ObjectGuid c = chaser->GetObjectGuid();
                const ObjectGuid k = prey->GetObjectGuid();
                const ObjectGuid w = walker->GetObjectGuid();
                auto chase = std::make_shared<Read>();
                auto wander = std::make_shared<Read>();

                At(300, [this, c, k, w]()
                {
                    Creature* chaser = Get(c); Creature* prey = Get(k); Creature* walker = Get(w);
                    if (!chaser || !prey || !walker) { return; }
                    chaser->Combat().Attack(prey, false);
                    chaser->Combat().AddThreat(prey, 1000.0f);
                    chaser->GetMotionMaster()->MoveChase(prey);
                    walker->GetMotionMaster()->MoveRandomAroundPoint(walker->Where().X(), walker->Where().Y(), walker->Where().Z(), 8.0f);
                });
                for (uint32 t = 500; t <= 12000; t += 100)
                {
                    At(t, [this, c, w, q, chase, wander]()
                    {
                        Send(Get(c), Get(q), *chase);
                        Send(Get(w), Get(q), *wander);
                    });
                }
                At(12500, [this, chase, wander]()
                {
                    Verdict("chase=" + Text(*chase) + " | wander=" + Text(*wander));
                });
            }

        private:
            struct Read
            {
                uint32 first = 0;     ///< the splines the move over the chase or wander used up
                uint32 second = 0;    ///< those of the move over the first point
                uint32 sent = 0;
            };

            /// Sends `unit` to a point while its spline runs, twice, and keeps how many spline numbers each call used up.
            void Send(Creature* unit, Creature* probe, Read& read)
            {
                if (!unit || !probe || read.sent >= 2 || unit->movespline->Finalized())
                {
                    return;
                }
                const float x = unit->Where().X() + (read.sent ? 8.0f : -8.0f), y = unit->Where().Y() + 8.0f;
                const float z = Ground(x, y, POINT_Z);
                probe->StopMoving(true);
                const uint32 before = probe->movespline->GetId();
                unit->GetMotionMaster()->MovePoint(1, x, y, z, false);
                probe->StopMoving(true);
                const uint32 used = probe->movespline->GetId() - before - 1;
                (read.sent ? read.second : read.first) = used;
                ++read.sent;
                Log("point %u: %u spline numbers used", read.sent, used);
            }

            static std::string Text(Read const& read)
            {
                if (read.sent < 2 || !read.second)
                {
                    return "INVALID(not sent twice over a running move)";
                }
                char text[48];
                snprintf(text, sizeof(text), "%s(%u/%u)", read.first <= read.second ? "OK" : "BUG", read.first, read.second);
                return text;
            }
        };
    }

    namespace
    {
        /// Wolves on their way to a point, two by a move and one by a charge, are each stunned or possessed from a script
        /// source. Its verdict is `cut=OK|BUG(stunned,possessed,charge)`, each 1 where the block ended the running spline.
        class ABlockedPointIsCut : public Scenario
        {
        public:
            ABlockedPointIsCut() : Scenario("a-blocked-point-is-cut", 3879) {}
            /// No player, but its place is among the player scenarios: the queue refuses one after them that holds none.
            bool UsesPlayer() const override { return true; }

            void Prepare() override
            {
                std::vector<ObjectGuid> guids;
                for (uint32 i = 0; i < 3; ++i)
                {
                    const float y = POINT_Y + 10.0f * float(i);
                    Creature* wolf = Spawn(POINT_WOLF, POINT_X, y, Ground(POINT_X, y, POINT_Z), 0.0f);
                    if (!wolf) { Verdict("cut=INVALID(spawn failed)"); return; }
                    Silence(wolf);
                    guids.push_back(wolf->GetObjectGuid());
                }

                At(300, [this, guids]()
                {
                    for (uint32 i = 0; i < 3; ++i)
                    {
                        Creature* wolf = Get(guids[i]); if (!wolf) { return; }
                        const float x = wolf->Where().X() - 30.0f, y = wolf->Where().Y();
                        if (i == 2)
                        {
                            wolf->GetMotionMaster()->MoveCharge(x, y, Ground(x, y, POINT_Z), 10.0f);
                        }
                        else
                        {
                            wolf->GetMotionMaster()->MovePoint(1, x, y, Ground(x, y, POINT_Z), false);
                        }
                    }
                });
                At(800, [this, guids]()
                {
                    std::string read;
                    bool ok = true;
                    for (uint32 i = 0; i < 3; ++i)
                    {
                        Creature* wolf = Get(guids[i]);
                        if (!wolf || wolf->movespline->Finalized()) { Verdict("cut=INVALID(a wolf is not on its way)"); return; }
                        const Motion::Inhibition what = i == 1 ? Motion::Inhibition::Possessed : Motion::Inhibition::Stunned;
                        const uint64 source = Motion::InhibitSource(Motion::SourceDomain::Script, wolf->GetObjectGuid().GetCounter(), 3879);
                        wolf->GetMotionMaster()->Inhibit(what, source);
                        const bool cut = wolf->movespline->Finalized();
                        ok = ok && cut;
                        read += (i ? "," : "") + std::string(cut ? "1" : "0");
                        wolf->GetMotionMaster()->Uninhibit(what, source);
                    }
                    Verdict(std::string("cut=") + (ok ? "OK" : "BUG") + "(" + read + ")");
                });
            }
        };
    }

    void RegisterPointOverScenarios(Runner& r)
    {
        r.Register(new ABlockedPointIsCut());
        r.Register(new PointReplacesAMoveWithoutAStop());
    }
}
