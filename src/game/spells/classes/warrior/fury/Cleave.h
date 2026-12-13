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

#ifndef MANGOSSERVER_SPELLS_CLASSES_WARRIOR_CLEAVE_H
#define MANGOSSERVER_SPELLS_CLASSES_WARRIOR_CLEAVE_H

#include "spells/classes/warrior/Warrior.h"

/**
 * @file Cleave.h
 * @brief Cleave's damage: the leaf of Cleave.cpp.
 *
 * The 4.3.4 client's text of Cleave (845) reads "strikes the target and a nearby ally, dealing ${6+$ap*0.45} physical
 * damage": 6 and 45 percent of attack power, typed here from the text (Spell.dbc's first effect holds 1). Cleave.cpp
 * registers one row, the effect-value row of 845 at its first effect. The effect runs for each target of its chain, so
 * every target takes the value; the second target is the spell's own chain of 2 and Glyph of Cleaving (58366) adds the
 * third as the generic jump-target modifier.
 */

namespace Warrior
{
    /// Registers Cleave's row on `registry`; answers 1, the rows registered.
    uint32 RegisterCleave(SpellHandlerRegistry& registry);

    /// Cleave.
    uint32 const CLEAVE = 845;

    /// The first effect's value at `attackPower`: 6 plus 45 percent of it, the fraction cut off.
    int32 CleaveValue(float attackPower);
}

#endif
