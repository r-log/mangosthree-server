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

/// The seat geometry of a vehicle: the seat point of a world point is the exact inverse of the world point of a seat
/// point, also through a carrier's seat.
#include "support/TestHarness.h"
#include "entities/creature/VehicleSeatMath.h"

#include <cmath>

namespace
{
    Geometry::Placement At(float x, float y, float z, float o)
    {
        Geometry::Placement pose;
        pose.MoveTo(x, y, z, o);
        return pose;
    }

    bool Near(Geometry::Vector3 const& a, Geometry::Vector3 const& b)
    {
        return std::fabs(a.x - b.x) < 0.001f && std::fabs(a.y - b.y) < 0.001f && std::fabs(a.z - b.z) < 0.001f;
    }
}

TEST(VehicleSeats_a_seat_ahead_of_a_turned_vehicle)
{
    // facing +y: two yards ahead and one up
    Geometry::Placement const vehicle = At(10.0f, 20.0f, 5.0f, Geometry::Placement::Pi() / 2);
    CHECK(Near(VehicleSeats::FromSeat(vehicle, Geometry::Vector3(2.0f, 0.0f, 1.0f)), Geometry::Vector3(10.0f, 22.0f, 6.0f)));
}

TEST(VehicleSeats_to_seat_inverts_from_seat)
{
    Geometry::Placement const vehicle = At(-3122.6f, -261.3f, 46.0f, 2.3f);
    Geometry::Vector3 const seat(1.5f, -0.75f, 2.0f);
    CHECK(Near(VehicleSeats::ToSeat(vehicle, VehicleSeats::FromSeat(vehicle, seat)), seat));
}

TEST(VehicleSeats_to_seat_inverts_from_seat_on_a_nested_vehicle)
{
    Geometry::Placement const carrier = At(100.0f, 200.0f, 10.0f, 1.0f);
    Geometry::Placement const turretSeat = At(3.0f, 1.0f, 2.0f, 4.0f);
    Geometry::Placement const turret = At(0.0f, 0.0f, 0.0f, 0.0f);
    Geometry::Placement composed = turret;
    composed.MoveTo(VehicleSeats::FromSeat(carrier, turretSeat.Pos()), carrier.Facing() + turretSeat.Facing());

    Geometry::Vector3 const seat(0.5f, -1.0f, 0.25f);
    Geometry::Vector3 const world = VehicleSeats::FromSeat(composed, seat);
    CHECK(Near(VehicleSeats::ToSeat(composed, world), seat));
}

TEST(VehicleSeats_a_seat_off_the_middle_line_exits_on_its_side_and_else_by_its_number)
{
    CHECK(VehicleSeats::ExitsLeft(1.5f, 0));
    CHECK(!VehicleSeats::ExitsLeft(-1.5f, 1));
    CHECK(VehicleSeats::ExitsLeft(0.0f, 1));
    CHECK(!VehicleSeats::ExitsLeft(0.0f, 2));
    CHECK(!VehicleSeats::ExitsLeft(0.0f, 0));
}

TEST(VehicleSeats_an_offset_seat_exits_a_yard_out_from_the_seat)
{
    // facing +x, so the left is +y
    Geometry::Vector3 const seat(10.0f, 20.0f, 8.0f), centre(10.0f, 20.0f, 5.0f);
    auto const yes = [](Geometry::Vector3 const&) { return true; };

    CHECK(Near(VehicleSeats::ExitSpot(seat, centre, 0.0f, true, 5.0f, yes), Geometry::Vector3(10.0f, 21.0f, 5.0f)));
    CHECK(Near(VehicleSeats::ExitSpot(seat, centre, 0.0f, false, 5.0f, yes), Geometry::Vector3(10.0f, 19.0f, 5.0f)));
    // facing +y: the left is -x
    float const north = Geometry::Placement::Pi() / 2;
    CHECK(Near(VehicleSeats::ExitSpot(seat, centre, north, true, 5.0f, yes), Geometry::Vector3(9.0f, 20.0f, 5.0f)));
}

TEST(VehicleSeats_a_seat_without_an_offset_exits_behind_the_middle)
{
    // facing +x, so the back is -x and the left +y
    Geometry::Vector3 const centre(10.0f, 20.0f, 5.0f);
    auto const yes = [](Geometry::Vector3 const&) { return true; };

    CHECK(Near(VehicleSeats::ExitSpotBehind(centre, 0.0f, true, 5.0f, yes), Geometry::Vector3(8.0f, 22.0f, 5.0f)));
    CHECK(Near(VehicleSeats::ExitSpotBehind(centre, 0.0f, false, 5.0f, yes), Geometry::Vector3(8.0f, 18.0f, 5.0f)));
    // facing +y: the back is -y and the left -x
    float const north = Geometry::Placement::Pi() / 2;
    CHECK(Near(VehicleSeats::ExitSpotBehind(centre, north, true, 5.0f, yes), Geometry::Vector3(8.0f, 18.0f, 5.0f)));
}

TEST(VehicleSeats_an_exit_out_of_sight_gives_way_to_the_other_side_and_then_the_centre)
{
    Geometry::Vector3 const seat(10.0f, 20.0f, 8.0f), centre(10.0f, 20.0f, 5.0f);
    auto const no = [](Geometry::Vector3 const&) { return false; };
    auto const leftOnly = [](Geometry::Vector3 const& spot) { return spot.y > 20.0f; };

    CHECK(Near(VehicleSeats::ExitSpot(seat, centre, 0.0f, false, 5.0f, leftOnly),
               Geometry::Vector3(10.0f, 21.0f, 5.0f)));
    CHECK(Near(VehicleSeats::ExitSpot(seat, centre, 0.0f, false, 5.0f, no), centre));
    CHECK(Near(VehicleSeats::ExitSpotBehind(centre, 0.0f, false, 5.0f, leftOnly),
               Geometry::Vector3(8.0f, 22.0f, 5.0f)));
    CHECK(Near(VehicleSeats::ExitSpotBehind(centre, 0.0f, false, 5.0f, no), centre));
}
