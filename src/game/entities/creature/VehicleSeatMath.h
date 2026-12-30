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
}

#endif
