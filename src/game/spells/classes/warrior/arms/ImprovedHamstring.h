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

#ifndef MANGOSSERVER_SPELLS_CLASSES_WARRIOR_IMPROVEDHAMSTRING_H
#define MANGOSSERVER_SPELLS_CLASSES_WARRIOR_IMPROVEDHAMSTRING_H

#include "spells/classes/warrior/Warrior.h"

/**
 * @file ImprovedHamstring.h
 * @brief Improved Hamstring's root and what it needs of Hamstring: the leaf of ImprovedHamstring.cpp.
 *
 * Improved Hamstring (12289 rank 1, 12668 rank 2) roots the target (23694: 5 seconds) only when the warrior re-applies
 * his Hamstring (1715), and at most once every 60 (rank 1) or 30 seconds (rank 2): the first effect's points.
 * The aura's proc runs after the hit has added the new Hamstring holder, so whether the target held his Hamstring
 * before the hit is noted by a row at the pre-hit hook of 1715, in the first script word of the talent's holder. The
 * proc row at the first effect of each rank reads the word: 0 fails the proc; 1 clears it, sets the proc cooldown and
 * casts the root. The retail 4.3.4 sniff (build 15595, 2012-05-28) shows 18 casts of 23694; 17 of the 20 repeat Hamstrings within 8
 * seconds got one, the 3 without inside 30 seconds of the last.
 */

namespace Warrior
{
    /// Registers the pre-hit row of Hamstring and the proc rows of the two ranks on `registry`; answers 3, the rows
    /// registered.
    uint32 RegisterImprovedHamstring(SpellHandlerRegistry& registry);

    /// Hamstring.
    uint32 const HAMSTRING = 1715;
    /// Improved Hamstring, rank 1 and rank 2.
    uint32 const IMPROVED_HAMSTRING_RANK_1 = 12289;
    uint32 const IMPROVED_HAMSTRING_RANK_2 = 12668;
    /// Improved Hamstring's root: 5 seconds, cast at the target.
    uint32 const IMPROVED_HAMSTRING_ROOT = 23694;

    /// The note the pre-hit row keeps for the proc row: 1 when the target held the warrior's Hamstring before this hit,
    /// else 0.
    int32 HamstringReappliedWord(bool heldBefore);

    /// The proc cooldown in milliseconds for the aura's first-effect `seconds` (60 at rank 1, 30 at rank 2); 0 for a
    /// value that is not positive.
    uint32 ImprovedHamstringCooldownMs(int32 seconds);
}

#endif
