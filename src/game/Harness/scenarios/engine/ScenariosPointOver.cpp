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

// A move to a point over a chase or a wander: it replaces the running spline without a stop first.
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

    void RegisterPointOverScenarios(Runner& r)
    {
        r.Register(new PointReplacesAMoveWithoutAStop());
    }
}
