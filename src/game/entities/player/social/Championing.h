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

#ifndef MANGOS_CHAMPIONING_H
#define MANGOS_CHAMPIONING_H

/**
 * @file Championing.h
 * @brief Which faction a worn tabard champions in a five-man dungeon, decoupled from Player.
 *
 * Every championing tabard casts aura 57818 and one champion spell. Capital city tabards name their
 * faction only through that spell; faction tabards name it in the item's RequiredReputationFaction.
 */

#include "Platform/Define.h"

namespace Championing
{
    /// The faction the champion spell of a capital city tabard stands for, 0 for any other spell.
    struct Capital
    {
        uint32 spell;
        uint32 faction;
    };

    static const Capital CAPITALS[] =
    {
        { 93795,   72 },    // Stormwind
        { 93805,   47 },    // Ironforge
        { 93806,   69 },    // Darnassus
        { 93821,   54 },    // Gnomeregan
        { 93811,  930 },    // Exodar
        { 93816, 1134 },    // Gilneas
        { 93825,   76 },    // Orgrimmar
        { 93827,  530 },    // Darkspear Trolls
        { 94462,   68 },    // Undercity
        { 94463,   81 },    // Thunder Bluff
        { 93828,  911 },    // Silvermoon City
        { 93830, 1133 }     // Bilgewater Cartel
    };

    /**
     * Whether a faction tabard counts a kill. The item level 75 tabards count in Northrend heroics and
     * the Northrend normals for level 75 and up; the item level 85 tabards count wherever the victim is
     * of level 84 or more, which is the level 85 heroics and the level 84 and 85 normals.
     */
    inline bool FactionTabardCounts(uint32 itemLevel, bool northrendMap, uint32 instanceLevelMin,
                                    bool heroic, uint32 victimLevel)
    {
        if (itemLevel == 75)
        {
            return northrendMap && (instanceLevelMin + 1 >= itemLevel || heroic);
        }

        return itemLevel == 85 && victimLevel >= 84;
    }
}

#endif
