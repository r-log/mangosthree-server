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

#ifndef MANGOSSERVER_SPELLS_CLASSES_WARRIOR_WHIRLWIND_H
#define MANGOSSERVER_SPELLS_CLASSES_WARRIOR_WHIRLWIND_H

#include "spells/classes/warrior/Warrior.h"

/**
 * @file Whirlwind.h
 * @brief Whirlwind's cooldown cut: the ids and the leaf of Whirlwind.cpp.
 *
 * The 4.3.4 client's text of Whirlwind (1680) reads "If Whirlwind deals damage to 4 or more targets with the main-hand
 * weapon, its cooldown will be reduced by $m3 sec": the third effect, which also triggers the off-hand hit 44949,
 * holds the 6. The 4 is typed here from the text. Whirlwind.cpp registers one row, the after-cast row of 1680.
 */

namespace Warrior
{
    /// Registers Whirlwind's row on `registry`; answers 1, the rows registered.
    uint32 RegisterWhirlwind(SpellHandlerRegistry& registry);

    /// Whirlwind.
    uint32 const WHIRLWIND = 1680;

    /// The targets the main hand must hit for the cooldown to be cut: the text's "4 or more".
    uint32 const WHIRLWIND_CUT_TARGETS = 4;

    /// The cooldown cut in milliseconds, given the third effect's value in seconds and the enemies the main hand hit:
    /// the value in milliseconds at four enemies or more, otherwise 0.
    uint32 WhirlwindCut(int32 seconds, uint32 enemiesHit);
}

#endif
