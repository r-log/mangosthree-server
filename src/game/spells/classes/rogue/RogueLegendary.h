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

#ifndef MANGOSSERVER_SPELLS_CLASSES_ROGUE_ROGUELEGENDARY_H
#define MANGOSSERVER_SPELLS_CLASSES_ROGUE_ROGUELEGENDARY_H

#include "spells/classes/rogue/Rogue.h"

/**
 * @file RogueLegendary.h
 * @brief The rogue's legendary daggers: the registration of RogueLegendary.cpp and its two chances.
 *
 * The daggers' equip spell 109939 (and 109956, 109960 of the two lesser stages) gives, on a melee hit, a chance of one
 * stack of agility (109941, 109955, 109959, 50 stacks). With the last stage a stack past 30 may start Fury of the
 * Destroyer (109949): the stacks go, five combo points come at once, and every finishing move gives five back (109950).
 * The client gives no chance: the numbers below are the ones the era's damage calculators use (a choice).
 */

namespace Rogue
{
    /// Registers the three stages' check and proc rows and Fury's proc row; answers the rows registered.
    uint32 RegisterRogueLegendary(SpellHandlerRegistry& registry);

    /// The chance in percent of one melee hit: 23.5 Assassination (182), 9.5 Combat (181), 27.5 Subtlety (183); 0 with
    /// no tree.
    float DaggerChance(uint32 primaryTree);

    /// The chance in percent that the stack just gained starts Fury: 0 up to 30 stacks, then 100 / (50 - stacks), 100
    /// from 49 on.
    float FuryChance(uint32 stacks);
}

#endif
