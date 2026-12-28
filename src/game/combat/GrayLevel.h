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

#ifndef MANGOSSERVER_COMBAT_GRAYLEVEL_H
#define MANGOSSERVER_COMBAT_GRAYLEVEL_H

#include "Platform/Define.h"

/**
 * The level a kill turns gray at, and whether a kill yields experience or honor, for code that cannot include
 * combat/Formulas.h (its includes reach the DBC stores, the config and Creature): the class scripts. Formulas.h
 * includes this header, so MaNGOS::XP::GetGrayLevel has one body.
 */
namespace MaNGOS
{
    namespace XP
    {
        /// The level at or below which a kill gives a killer of level `pl_level` nothing: 0 up to level 5, then
        /// level - 5 - level / 10 up to 39, level - 1 - level / 5 up to 59, level - 9 above.
        inline uint32 GetGrayLevel(uint32 pl_level)
        {
            if (pl_level <= 5)
            {
                return 0;
            }
            else if (pl_level <= 39)
            {
                return pl_level - 5 - pl_level / 10;
            }
            else if (pl_level <= 59)
            {
                return pl_level - 1 - pl_level / 5;
            }
            else
            {
                return pl_level - 9;
            }
        }

        /// A kill's experience from its base: an elite gives twice, the victim's creature_template.ExperienceMultiplier
        /// scales it (1 for anything that is not a creature), then the realm's kill rate.
        inline uint32 ScaleKillXp(uint32 baseXp, bool elite, float creatureMultiplier, float rate)
        {
            return uint32((elite ? baseXp * 2 : baseXp) * creatureMultiplier * rate);
        }

        /// Whether the unit of level `killerLevel` gets experience or honor for a kill of a unit of level
        /// `victimLevel` that `victimGrantsExperience` (Unit::GrantsXPAtKill): the victim's level is above the
        /// killer's gray level. Player::isHonorOrXPTarget's rule, which Unit keeps protected.
        inline bool YieldsExperienceOrHonor(uint32 killerLevel, uint32 victimLevel, bool victimGrantsExperience)
        {
            return victimLevel > GetGrayLevel(killerLevel) && victimGrantsExperience;
        }
    }
}

#endif // MANGOSSERVER_COMBAT_GRAYLEVEL_H
