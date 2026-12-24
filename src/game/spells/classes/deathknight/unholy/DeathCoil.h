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

#ifndef MANGOSSERVER_SPELLS_CLASSES_DEATHKNIGHT_DEATHCOIL_H
#define MANGOSSERVER_SPELLS_CLASSES_DEATHKNIGHT_DEATHCOIL_H

#include "spells/classes/deathknight/DeathKnight.h"

/**
 * @file DeathCoil.h
 * @brief Death Coil: the ids and leaves of DeathCoil.cpp.
 *
 * Death Coil (47541) casts its damage (47632) at an enemy with the dummy effect's value, or its heal (47633) at an
 * undead friend with that value times 3.5, which is what the client's heal text gives against its damage. The two
 * starting-zone versions (52375 and 59134) heal for the value times 1.5, as their own text does (0.6 against 0.4).
 * The death knight's T8 relic (64962) adds the amount of its dummy effect to Death Coil's damage.
 */

namespace DeathKnight
{
    /// Registers Death Coil's three dummy-effect rows and the damage's effect-value row; answers 4.
    uint32 RegisterDeathCoil(SpellHandlerRegistry& registry);

    /// The heal of a Death Coil whose dummy effect is `value`: `halves` halves of it (7 for 47541, 3 for the others).
    int32 DeathCoilHeal(int32 value, int32 halves);

    uint32 const DEATH_COIL = 47541;
    uint32 const DEATH_COIL_DAMAGE = 47632;
    uint32 const DEATH_COIL_HEAL = 47633;
    uint32 const DEATH_COIL_STARTING_ZONE[] = { 52375, 59134 };
    uint32 const DEATH_KNIGHT_T8_RELIC = 64962;
}

#endif
