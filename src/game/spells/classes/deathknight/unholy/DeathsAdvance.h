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

#ifndef MANGOSSERVER_SPELLS_CLASSES_DEATHKNIGHT_DEATHSADVANCE_H
#define MANGOSSERVER_SPELLS_CLASSES_DEATHKNIGHT_DEATHSADVANCE_H

#include "spells/classes/deathknight/DeathKnight.h"

/**
 * @file DeathsAdvance.h
 * @brief Death's Advance: the ids and rows of DeathsAdvance.cpp.
 *
 * The talent (96269, 96270) puts the speed floor (96268) on the death knight while both Unholy rune places are on
 * cooldown, whatever rune stands in them. It is asked at the end of each of his casts, and the floor's own tick ends
 * it within a second of one place being ready again.
 */

namespace DeathKnight
{
    /// Registers the talent's two check-proc rows and the floor's periodic tick row; answers 3.
    uint32 RegisterDeathsAdvance(SpellHandlerRegistry& registry);

    uint32 const DEATHS_ADVANCE_FLOOR = 96268;
    uint32 const DEATHS_ADVANCE_RANK_1 = 96269;
    uint32 const DEATHS_ADVANCE_RANK_2 = 96270;
}

#endif
