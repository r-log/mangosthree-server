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

#ifndef MANGOS_H_GATHERRULES
#define MANGOS_H_GATHERRULES

#include "Platform/Define.h"

/// The numbers of gathering, as leaves over levels: the experience of a herb or ore node and the skill a corpse needs
/// to be skinned.

namespace Spells
{
    /// The experience of a mining or herb node of `nodeLevel`, the item level of the best herb or ore it gave, for a
    /// character of that level. An approximation: a 2012 wiki's formulas, worked out from players' own readings, by the
    /// expansion of the node (classic to 59, Outland 60 to 70, Northrend to 80, Cataclysm from 81). Its Northrend line
    /// reads "100 * level - 6600" beside the range "1400 to 2400"; the range is taken, which also joins the lines on
    /// both sides of it.
    inline uint32 GatherNodeXp(uint32 nodeLevel)
    {
        if (!nodeLevel)
        {
            return 0;
        }
        if (nodeLevel < 50)
        {
            return (1276 * nodeLevel + 50) / 100;
        }
        if (nodeLevel < 60)
        {
            return 25 * nodeLevel - 550;
        }
        if (nodeLevel <= 70)
        {
            return 20 * nodeLevel - 200;
        }
        if (nodeLevel <= 80)
        {
            return 100 * nodeLevel - 5600;
        }
        return 750 * nodeLevel - 58250;
    }

    /// What a character of `playerLevel` gets of GatherNodeXp(nodeLevel). The same wiki: a node above him gives 2.6%
    /// less for each level (seen for one and two levels, taken no lower than a tenth), and a node more than five levels
    /// below him shrinks as a quest does: 80, 60, 40, 20 and then 10 percent.
    inline uint32 GatherXp(uint32 nodeLevel, uint32 playerLevel)
    {
        uint32 permille = 1000;
        if (nodeLevel > playerLevel)
        {
            uint32 const less = 26 * (nodeLevel - playerLevel);
            permille = less < 900 ? 1000 - less : 100;
        }
        else if (playerLevel - nodeLevel > 5)
        {
            uint32 const past = playerLevel - nodeLevel - 5;
            permille = past < 5 ? 1000 - 200 * past : 100;
        }
        return (GatherNodeXp(nodeLevel) * permille + 500) / 1000;
    }

    /// Nefarian (Blackwing Descent), the one corpse that needs more than the other bosses'.
    constexpr uint32 kSkinningNefarianEntry = 41376;

    /// The Skinning a corpse of `level` needs, which is also the level its skill-up is judged by (a 2012 wiki's table):
    /// 1 to level 10, ten a level less 100 to 20, five a level to 73, then 375 at 74 by ten a level to 435 at 80, by
    /// five to 450 at 83, by twenty to 530 at 87; the raid bosses above need 530 too, and Nefarian 550.
    inline uint32 SkinningSkillNeeded(uint32 level, uint32 entry)
    {
        if (entry == kSkinningNefarianEntry)
        {
            return 550;
        }
        if (level <= 10)
        {
            return 1;
        }
        if (level <= 20)
        {
            return 10 * level - 100;
        }
        if (level <= 73)
        {
            return 5 * level;
        }
        if (level <= 80)
        {
            return 10 * level - 365;
        }
        if (level <= 83)
        {
            return 5 * level + 35;
        }
        return level <= 87 ? 470 + 20 * (level - 84) : 530;
    }
}

#endif
