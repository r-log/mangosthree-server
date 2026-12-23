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

#ifndef MANGOSSERVER_SPELLS_CLASSES_WARRIOR_SUNDERARMOR_H
#define MANGOSSERVER_SPELLS_CLASSES_WARRIOR_SUNDERARMOR_H

#include "spells/classes/warrior/Warrior.h"

#include <list>

class Unit;

/**
 * @file SunderArmor.h
 * @brief The second target of Glyph of Sunder Armor: the leaves of SunderArmor.cpp.
 *
 * Sunder Armor (7386) has one effect, a trigger-spell effect that casts the debuff (58567) at the unit the cast
 * names. The 4.3.4 client's text of Glyph of Sunder Armor (58387) reads "When you use Sunder Armor or Devastate, a
 * second nearby target also receives Sunder Armor." SunderArmor.cpp registers one row, the select-targets row of 7386
 * at its effect: a warrior who holds the glyph has the nearest other enemy within SUNDER_ARMOR_REACH of the cast's unit
 * target put in the list, so the effect casts the debuff at both. Devastate's second target (Devastate.cpp) takes the
 * same reach and the same pick.
 */

namespace Warrior
{
    /// Registers the select-targets row of Sunder Armor on `registry`; answers the rows registered (1).
    uint32 RegisterSunderArmor(SpellHandlerRegistry& registry);

    /// Sunder Armor.
    uint32 const SUNDER_ARMOR = 7386;

    /// Glyph of Sunder Armor.
    uint32 const GLYPH_OF_SUNDER_ARMOR = 58387;

    /// The yards around the unit a cast names within which the glyph looks for its second enemy: the combat range of
    /// the melee spells (the client's range of Sunder Armor and of Devastate, 5), which the engine's melee chain used.
    float const SUNDER_ARMOR_REACH = 5.0f;

    /// The unit of `around` nearest to `center` that is neither `center` nor in `taken`; NULL when there is none. The
    /// order of `around` settles a tie.
    Unit* NearestOtherEnemy(Unit const& center, std::list<Unit*> const& around, std::list<Unit*> const& taken);
}

#endif
