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

#ifndef MANGOS_H_PROJECTILERULES
#define MANGOS_H_PROJECTILERULES

#include "Utilities/ObjectGuid.h"

/// The rule for a missile the client reports to have hit something on its way (CMSG_UPDATE_PROJECTILE_POSITION).
namespace Spells
{
    /// What the client sends: the missile's caster, spell and cast count, and where it hit.
    struct ProjectileReport
    {
        ObjectGuid caster;
        uint32 spellId = 0;
        uint8 castCount = 0;
        float x = 0.0f, y = 0.0f, z = 0.0f;
    };

    /// The units whose missiles the reporting client watches: its player, the unit he moves now, his pet.
    struct ProjectileShooter
    {
        ObjectGuid player;
        ObjectGuid mover;
        ObjectGuid pet;
    };

    /// A cast in flight, as the rule reads it: where it was launched from and the point it was aimed at.
    struct ProjectileFlight
    {
        ObjectGuid caster;
        uint32 spellId = 0;
        uint8 castCount = 0;
        float launchX = 0.0f, launchY = 0.0f, launchZ = 0.0f;
        float aimX = 0.0f, aimY = 0.0f, aimZ = 0.0f;
        bool aimedAtPoint = false;          ///< a destination and a trajectory
        bool collides = false;              ///< its missile is one the client reports (kMissileCollisionFlags)
        bool reported = false;              ///< a report for this cast was taken already
    };

    /// What a flying cast keeps for a report.
    struct MissileState
    {
        float launchX = 0.0f, launchY = 0.0f, launchZ = 0.0f;
        bool reported = false;
    };

    /// The SpellMissile.dbc flags of a missile whose collision in flight the client reports.
    inline constexpr uint32 kMissileCollisionFlags = 0x3C;

    /// Yards the reported point may lie off the shot: a vehicle's muzzle is off its centre.
    inline constexpr float kProjectilePointTolerance = 5.0f;

    /// Whether `guid` is one of the shooter's units.
    bool IsShootersUnit(ProjectileShooter const& shooter, ObjectGuid guid);

    /// Whether `report` moves the hit of `flight`: the shooter's own cast of a colliding missile, the first report for
    /// it, and a point of the map near the shot. Near means: horizontally within kProjectilePointTolerance of the line
    /// from the launch point to the aimed one, no lower than the lower of the two less that tolerance, and no higher
    /// than the higher of the two plus the shot's horizontal length, for its arc, and the tolerance.
    bool AcceptsProjectileImpact(ProjectileShooter const& shooter, ProjectileReport const& report,
                                 ProjectileFlight const& flight);
}

#endif
