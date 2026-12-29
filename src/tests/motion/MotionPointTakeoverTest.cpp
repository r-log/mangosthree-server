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

// A move to a point over a chase or a wander: the displaced move sends no stop, the point's leg replaces it.

#include "support/TestHarness.h"
#include "BehaviourModel.h"
#include <vector>
#include "DefaultMoves.h"
#include "TrackingMoves.h"

using namespace Motion;

namespace
{
    /// Neither finish draws or routes: every answer here is inert.
    class NullServices : public Services
    {
        public:
            bool RandomPoint(Vector3 const&, float, Vector3&) override { return false; }
            bool Ground(Vector3 const&, float&) override { return false; }
            float Frand(float min, float) override { return min; }
            uint32 Urand(uint32 min, uint32) override { return min; }
            int32 Irand(int32 min, int32) override { return min; }
            RouteResult Route(Vector3 const&, Vector3 const&, PointsArray&) override { return RouteResult(); }
            void ResetRoute() override {}
            bool CanMove() const override { return true; }
            bool Casting() const override { return false; }
            bool WaypointPaused() const override { return false; }
            bool Anchor(Vector3&) const override { return false; }
            bool CanFly() const override { return false; }
            bool StandingSpot(Vector3 const&, float, float, Vector3&) override { return false; }
            bool Fright(uint64, Vector3&, float&) override { return false; }
            bool GroundPoint(Vector3 const&, Vector3&) override { return false; }
            bool ClaimHeld(Motion::Kind) const override { return false; }
    };

    /// A chase of unit 42 at no offset, head-on, its drift re-checked every second.
    ChaseBehaviour::Params Chasing(uint64 target = 42)
    {
        ChaseBehaviour::Params p;
        p.target = target;
        p.offset = 0.0f;
        p.angle = 0.0f;
        p.routineMs = 1000;
        return p;
    }
}

TEST(MotionPointTakeover_AMoveAPointTakesOverSendsNoStop)
{
    NullServices svc;
    Sight s;
    s.pointNext = true;
    WanderBehaviour::Params p;
    p.radius = 10.0f;
    WanderBehaviour w(p);
    CHECK(!w.Finish(FinishReason::Overridden, s, svc).interrupt);
    ChaseBehaviour c(Chasing());
    CHECK(!c.Finish(FinishReason::Overridden, s, svc).interrupt);
    s.canMove = false;                                   // the point lays no leg: the old one is cut
    CHECK(w.Finish(FinishReason::Overridden, s, svc).interrupt);
    CHECK(c.Finish(FinishReason::Overridden, s, svc).interrupt);
}
