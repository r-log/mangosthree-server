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

#ifndef MANGOS_TESTS_SPELLS_PALADIN_PALADINTESTHELPERS_H
#define MANGOS_TESTS_SPELLS_PALADIN_PALADINTESTHELPERS_H

#include "TestHarness.h"
#include "spells/SpellScriptHooks.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "ObjectGuid.h"
#include "SharedDefines.h"

/// What the paladin test files share, kept once here in namespace PaladinTests: the spell ids of the Holy Power
/// mechanics and a unit guid. A file adds what its own bodies need below the last one, in the stack order of the PRs
/// that add them; no mutable object is shared between files.

namespace PaladinTests
{
    // The Holy Power spells (Spell.dbc): Crusader Strike, whose third effect gives the Holy Power; Zealotry, which adds
    // 2 to it (aura 107, misc 23, on Crusader Strike's third effect); Divine Purpose, which makes the next spender free
    // (aura 108, misc 14, -100% cost); Inquisition, which lasts 4 s for each Holy Power spent; Word of Glory.
    uint32 const CRUSADER_STRIKE = 35395;
    uint32 const ZEALOTRY = 85696;
    uint32 const DIVINE_PURPOSE = 90174;
    uint32 const INQUISITION = 84963;
    uint32 const WORD_OF_GLORY = 85673;

    // The bar of Holy Power: power 9, three at most.
    uint32 const HOLY_POWER_MAXIMUM = 3;

    // The guid of the unit of `entry` and `counter`, as a creature carries it.
    inline ObjectGuid UnitGuid(uint32 entry, uint32 counter)
    {
        return ObjectGuid(HIGHGUID_UNIT, entry, counter);
    }
}

#endif
