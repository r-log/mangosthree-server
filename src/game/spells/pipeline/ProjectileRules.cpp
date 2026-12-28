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

#include "ProjectileRules.h"
#include "data/records/MapGeometry.h"

#include <algorithm>
#include <cmath>

namespace Spells
{
    bool IsShootersUnit(ProjectileShooter const& shooter, ObjectGuid guid)
    {
        return guid && (guid == shooter.player || guid == shooter.mover || guid == shooter.pet);
    }

    bool AcceptsProjectileImpact(ProjectileShooter const& shooter, ProjectileReport const& report,
                                 ProjectileFlight const& flight)
    {
        if (!IsShootersUnit(shooter, report.caster) || report.caster != flight.caster ||
            report.spellId != flight.spellId || report.castCount != flight.castCount)
        {
            return false;
        }
        if (!flight.aimedAtPoint || !flight.collides || flight.reported ||
            !MaNGOS::IsValidMapCoord(report.x, report.y, report.z))
        {
            return false;
        }
        // the point of the shot's ground line nearest to the reported one
        float const dx = flight.aimX - flight.launchX;
        float const dy = flight.aimY - flight.launchY;
        float const squared = dx * dx + dy * dy;
        float const along = squared > 0.0f
                            ? std::clamp(((report.x - flight.launchX) * dx + (report.y - flight.launchY) * dy) / squared,
                                         0.0f, 1.0f)
                            : 0.0f;
        float const aside = std::hypot(report.x - (flight.launchX + along * dx), report.y - (flight.launchY + along * dy));
        float const lowest = std::min(flight.launchZ, flight.aimZ) - kProjectilePointTolerance;
        float const highest = std::max(flight.launchZ, flight.aimZ) + std::sqrt(squared) + kProjectilePointTolerance;
        return aside <= kProjectilePointTolerance && report.z >= lowest && report.z <= highest;
    }
}
