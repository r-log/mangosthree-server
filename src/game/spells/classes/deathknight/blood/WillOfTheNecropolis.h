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

#ifndef MANGOSSERVER_SPELLS_CLASSES_DEATHKNIGHT_WILLOFTHENECROPOLIS_H
#define MANGOSSERVER_SPELLS_CLASSES_DEATHKNIGHT_WILLOFTHENECROPOLIS_H

#include "spells/classes/deathknight/DeathKnight.h"

/**
 * @file WillOfTheNecropolis.h
 * @brief Will of the Necropolis: what WillOfTheNecropolis.cpp registers.
 *
 * Will of the Necropolis is a talent of the Blood tree (52284, 81163 and 81164: 8, 16 and 25 percent). When an enemy's
 * damage takes the death knight from 30 percent of his maximum health or more to below that, Rune Tap is ready again,
 * the next one costs nothing (96171, 8 s) and all damage taken is cut by the rank's amount (81162, 8 s), once in 45 s:
 * the 45 s are 81162's cooldown, which a login or a respec keeps.
 * The client's own aura would start 81162 from every hit taken, so its proc is refused and a damage-taken row does
 * what the text says.
 */

namespace DeathKnight
{
    /// Registers the check-proc and damage-taken rows of the talent's three ranks on `registry`; answers 6, the rows
    /// registered.
    uint32 RegisterWillOfTheNecropolis(SpellHandlerRegistry& registry);
}

#endif
