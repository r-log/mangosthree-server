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

#ifndef MANGOSSERVER_SPELLS_CLASSES_DEATHKNIGHT_SUDDENDOOM_H
#define MANGOSSERVER_SPELLS_CLASSES_DEATHKNIGHT_SUDDENDOOM_H

#include "spells/classes/deathknight/DeathKnight.h"

/**
 * @file SuddenDoom.h
 * @brief Sudden Doom (49018, 49529, 49530): what SuddenDoom.cpp registers.
 *
 * A landed white swing of the main hand may give 81340, which makes the next Death Coil free. The world's proc row of
 * each rank holds its procs a minute (1, 2 and 3), reckoned from the main-hand weapon's base speed. A check-proc row
 * refuses the off hand and every spell. With tier 13's two pieces (105609) 81340 may hold two charges.
 */

namespace DeathKnight
{
    uint32 const SUDDEN_DOOM_BUFF = 81340;

    /// Registers the check-proc and on-proc rows of the three ranks on `registry`; answers 6, the rows registered.
    uint32 RegisterSuddenDoom(SpellHandlerRegistry& registry);
}

#endif
