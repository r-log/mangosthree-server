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

/**
 * @file VehicleSeatMath.h
 * The geometry of a vehicle's seats, with no unit and no map.
 */

#ifndef MANGOSSERVER_VEHICLE_SEAT_MATH_H
#define MANGOSSERVER_VEHICLE_SEAT_MATH_H

#include "Geometry/Placement.h"

#include <cmath>
#include <cstdint>

namespace VehicleSeats
{
    /// The world point of `seat`, a point in the vehicle's own frame, for a vehicle standing at `vehicle`.
    inline Geometry::Vector3 FromSeat(Geometry::Placement const& vehicle, Geometry::Vector3 const& seat)
    {
        return vehicle.Basis().localToWorld(seat);
    }

    /// FromSeat's inverse: `world` as a point in the frame of a vehicle standing at `vehicle`.
    inline Geometry::Vector3 ToSeat(Geometry::Placement const& vehicle, Geometry::Vector3 const& world)
    {
        const Geometry::Vector3 delta = world - vehicle.Pos();
        const Geometry::Vector3 flat =
            vehicle.Basis().rot.transpose().mul(Geometry::Vector3(delta.x, delta.y, 0.0f));
        return Geometry::Vector3(flat.x, flat.y, delta.z);
    }

    /// How far out from its seat a rider is set down, when the seat has an offset.
    float const EXIT_STEP = 1.0f;
    /// How far behind and how far to the side of the vehicle's middle a rider of a seat without an offset is set down:
    /// 2.83 yd at 135 degrees from the facing, as measured in a retail 4.3.4 capture.
    float const EXIT_BACK = 2.0f;
    float const EXIT_SIDE = 2.0f;
    /// A floor farther than this from the vehicle's height is not where a rider is set down.
    float const EXIT_FLOOR_REACH = 10.0f;

    /// Whether a rider of seat number `seat`, whose attachment point is `offsetY` to the vehicle's left, leaves to the
    /// left: a seat off the middle line on the side it is on, else left for an odd seat and right for an even one.
    inline bool ExitsLeft(float offsetY, uint8_t seat)
    {
        return offsetY != 0.0f ? offsetY > 0.0f : seat % 2 != 0;
    }

    /// `own`, the spot on the rider's side; when `seen` refuses it, `other`; and both refused, `centre`.
    template<class Seen>
    Geometry::Vector3 ChooseExit(Geometry::Vector3 const& own, Geometry::Vector3 const& other,
                                 Geometry::Vector3 const& centre, Seen seen)
    {
        if (seen(own))
        {
            return own;
        }
        return seen(other) ? other : centre;
    }

    /**
     * Where a rider leaving `seat` (the world point of a seat with an offset) is set down, for a vehicle facing
     * `facing`: EXIT_STEP straight out from the seat, to the left when `left` says so, else to the right; at `height`.
     * ChooseExit says what gives way to what. The retail capture covers seats without an offset only: this is our
     * reading.
     */
    template<class Seen>
    Geometry::Vector3 ExitSpot(Geometry::Vector3 const& seat, Geometry::Vector3 const& centre, float facing, bool left,
                               float height, Seen seen)
    {
        // (-sin, cos) is the vehicle's left
        const float step = left ? EXIT_STEP : -EXIT_STEP;
        const float dx = -std::sin(facing) * step, dy = std::cos(facing) * step;
        const Geometry::Vector3 own(seat.x + dx, seat.y + dy, height);
        const Geometry::Vector3 other(seat.x - dx, seat.y - dy, height);
        return ChooseExit(own, other, centre, seen);
    }

    /**
     * Where a rider leaving a seat without an offset is set down, for a vehicle whose middle is `centre` and which
     * faces `facing`: EXIT_BACK behind the middle and EXIT_SIDE to the left when `left` says so, else to the right; at
     * `height`. ChooseExit says what gives way to what.
     */
    template<class Seen>
    Geometry::Vector3 ExitSpotBehind(Geometry::Vector3 const& centre, float facing, bool left, float height, Seen seen)
    {
        const float fx = std::cos(facing), fy = std::sin(facing);
        const float x = centre.x - fx * EXIT_BACK, y = centre.y - fy * EXIT_BACK;
        const float side = left ? EXIT_SIDE : -EXIT_SIDE;
        const Geometry::Vector3 own(x - fy * side, y + fx * side, height);
        const Geometry::Vector3 other(x + fy * side, y - fx * side, height);
        return ChooseExit(own, other, centre, seen);
    }
}

#endif
