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

#ifndef MANGOS_H_FISHINGRULES
#define MANGOS_H_FISHINGRULES

#include "Platform/Define.h"

#include <algorithm>

/// Fishing of 4.3: what a cast into open water gives, when a catch raises the skill, and the loot list of sea water.
namespace FishingRules
{
    /// The loot list of an area's sea water stands this far above the area's own in `fishing_loot_template`.
    uint32 const kSeaList = 100000;

    /// The skill from which a water gives no junk, from its row in `skill_fishing_base_level` (0: it has none).
    inline int32 NoJunkSkill(int32 zoneRow)
    {
        return std::max(1, zoneRow + 95);
    }

    /// The chance, 0 to 1, that a cast into open water brings up a catch and not junk: the share of the no-junk
    /// skill that the fisher has, squared.
    inline float CatchChance(int32 skill, int32 zoneRow)
    {
        float const share = std::min(1.0f, float(std::max(0, skill)) / float(NoJunkSkill(zoneRow)));
        return share * share;
    }

    /// A catch raises the skill with `chance` (0 to 1), and the `atMost`-th catch since the last point always does.
    struct SkillUp
    {
        float chance;
        uint32 atMost;
    };

    /// By the skill without bonuses: on average 1.0 catches a point below 100, 1.6 below 200, 1.9 below 300,
    /// 3.6 below 450 and 5.5 from there, about 1400 catches to 525.
    inline SkillUp SkillUpAt(uint32 skill)
    {
        if (skill < 100)
        {
            return { 1.0f, 1 };
        }
        if (skill < 200)
        {
            return { 0.4f, 2 };
        }
        if (skill < 300)
        {
            return { 0.1f, 2 };
        }
        if (skill < 450)
        {
            return { 0.25f, 8 };
        }
        return { 0.164f, 13 };
    }
}

#endif
