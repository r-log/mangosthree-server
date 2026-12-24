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

#ifndef MANGOSSERVER_SPELLS_CLASSES_DEATHKNIGHT_DEATHPACT_H
#define MANGOSSERVER_SPELLS_CLASSES_DEATHKNIGHT_DEATHPACT_H

#include "spells/classes/deathknight/pets/Ghoul.h"

/**
 * @file DeathPact.h
 * @brief Death Pact: the leaves of DeathPact.cpp.
 *
 * Death Pact (48743) kills an undead minion (effect 1) and heals the death knight for a share of his maximum health
 * (effect 2). It takes his own ghoul, with no target chosen; with no ghoul, one of his army.
 */

class Unit;

namespace DeathKnight
{
    /// Registers Death Pact's cast check and target rows; answers 2, the rows.
    uint32 RegisterDeathPact(SpellHandlerRegistry& registry);

    /// Death Pact, as cast.
    uint32 const DEATH_PACT = 48743;

    /// The unit Death Pact takes: his ghoul (pet or guardian), else one of his army; living, within `range`. NULL: none.
    Unit* PactMinion(Unit const& knight, float range);
}

#endif
