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

#ifndef MANGOSSERVER_SPELLS_CLASSES_WARRIOR_COLOSSUSSMASH_H
#define MANGOSSERVER_SPELLS_CLASSES_WARRIOR_COLOSSUSSMASH_H

#include "spells/classes/warrior/Warrior.h"

/**
 * @file ColossusSmash.h
 * @brief Colossus Smash's glyph: the ids of ColossusSmash.cpp.
 *
 * Colossus Smash (86346) puts its armor-ignoring aura (aura 345, 100) on the target itself; the engine reads that aura
 * in UnitCombat::CalcArmorReducedDamage. The 4.3.4 client's text adds "Your Colossus Smash also applies the Sunder
 * Armor effect to your target" under Glyph of Colossus Smash (89003). ColossusSmash.cpp registers one row, the
 * after-hit row of 86346: a warrior who holds the glyph casts Sunder Armor (58567) at the target, triggered, with the
 * hit.
 */

namespace Warrior
{
    /// Registers Colossus Smash's row on `registry`; answers 1, the rows registered.
    uint32 RegisterColossusSmash(SpellHandlerRegistry& registry);

    /// Colossus Smash.
    uint32 const COLOSSUS_SMASH = 86346;

    /// Glyph of Colossus Smash.
    uint32 const GLYPH_OF_COLOSSUS_SMASH = 89003;

    /// The Sunder Armor effect the glyph puts on the target.
    uint32 const SUNDER_ARMOR_EFFECT = 58567;
}

#endif
