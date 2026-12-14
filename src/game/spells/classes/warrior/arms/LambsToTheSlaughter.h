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

#ifndef MANGOSSERVER_SPELLS_CLASSES_WARRIOR_LAMBSTOTHESLAUGHTER_H
#define MANGOSSERVER_SPELLS_CLASSES_WARRIOR_LAMBSTOTHESLAUGHTER_H

#include "spells/classes/warrior/Warrior.h"

/**
 * @file LambsToTheSlaughter.h
 * @brief Lambs to the Slaughter: the leaves of LambsToTheSlaughter.cpp.
 *
 * The 4.3.4 client's text reads "Your Mortal Strike also refreshes the duration of your Rend on the target and
 * increases the damage of your Mortal Strike, Colossus Smash, Overpower and Slam by 10%, stacking up to 3 times". The
 * aura (84583, 84587, 84588: a proc on a hit of Mortal Strike, chance 100, effect 0 a proc trigger of the stacking buff
 * 84584, 84585, 84586) already gives the buff; LambsToTheSlaughter.cpp registers an on-proc row of the three ranks that
 * refreshes the warrior's Rend (94009) on the victim to its whole duration first. The retail 4.3.4 sniff (build 15595,
 * 2012-05-28) shows 69 of 70 Mortal Strikes at a target that held the warrior's Rend refresh it (15129 to 17930 ms left
 * after the hit).
 */

namespace Warrior
{
    /// Registers the three ranks' rows on `registry`; answers 3, the rows registered.
    uint32 RegisterLambsToTheSlaughter(SpellHandlerRegistry& registry);

    /// Lambs to the Slaughter, ranks 1 to 3.
    uint32 const LAMBS_TO_THE_SLAUGHTER_RANK_1 = 84583;
    uint32 const LAMBS_TO_THE_SLAUGHTER_RANK_2 = 84587;
    uint32 const LAMBS_TO_THE_SLAUGHTER_RANK_3 = 84588;
}

#endif
