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


#ifndef MANGOSSERVER_SPELLS_CLASSES_WARRIOR_THUNDERSTRUCK_H
#define MANGOSSERVER_SPELLS_CLASSES_WARRIOR_THUNDERSTRUCK_H

#include "spells/classes/warrior/Warrior.h"

/**
 * @file Thunderstruck.h
 * @brief Thunderstruck's one stack for each Thunder Clap: the leaves of Thunderstruck.cpp.
 *
 * Thunderstruck (80979, 80980) casts its buff (87095, 87096) at a Thunder Clap of the warrior's. A Thunder Clap hits
 * every enemy around him, and each hit is one proc event of the same cast, so the buff would come once for each enemy
 * hit. Thunderstruck.cpp registers one row on each rank, at the on-proc hook of the trigger effect: the first hit of a
 * cast goes on and the engine casts the buff (the chance is 100, so nothing is rolled); a later hit of the same cast
 * answers that it cannot trigger. The buff's spend by the next Shockwave is the engine's charged modifier.
 */

namespace Warrior
{
    /// Registers the on-proc rows of Thunderstruck's two ranks on `registry`; answers the rows registered (2).
    uint32 RegisterThunderstruck(SpellHandlerRegistry& registry);

    /// Thunderstruck (rank 1, rank 2), the passives of the Protection tree.
    uint32 const THUNDERSTRUCK_RANK_1 = 80979;
    uint32 const THUNDERSTRUCK_RANK_2 = 80980;
}

#endif
