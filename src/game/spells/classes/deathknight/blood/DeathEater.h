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

#ifndef MANGOSSERVER_SPELLS_CLASSES_DEATHKNIGHT_DEATHEATER_H
#define MANGOSSERVER_SPELLS_CLASSES_DEATHKNIGHT_DEATHEATER_H

#include "spells/classes/deathknight/DeathKnight.h"

class Unit;

/**
 * @file DeathEater.h
 * @brief Death Eater (90507): the attack power of the damage four piece bonus of tier 11 (90459).
 *
 * The bonus gives one stack of Death Eater for each death rune the death knight gains and each time his Killing
 * Machine talent triggers. Killing Machine's buff (51124) and Blood Tap's rune are counted by the rows of this file;
 * the runes an ability leaves behind are counted by the files that convert them, which call GrantDeathEater.
 */

namespace DeathKnight
{
    /// Registers the aura-apply rows on Blood Tap and Killing Machine's buff; answers 2, the rows registered.
    uint32 RegisterDeathEater(SpellHandlerRegistry& registry);

    /// A death knight with the bonus casts Death Eater at himself `count` times; nothing without it.
    void GrantDeathEater(Unit& knight, uint32 count);

    uint32 const BLOOD_TAP = 45529;
    uint32 const KILLING_MACHINE_BUFF = 51124;
    uint32 const DEATH_EATER_BONUS = 90459;
    uint32 const DEATH_EATER = 90507;
}

#endif
