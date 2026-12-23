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

#ifndef MANGOS_TESTS_SPELLS_WARRIOR_WARRIORTESTHELPERS_H
#define MANGOS_TESTS_SPELLS_WARRIOR_WARRIORTESTHELPERS_H

#include "TestHarness.h"
#include "spells/SpellScriptHooks.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "Utilities/ObjectGuid.h"
#include "data/dbc/SharedDefines.h"

/// What the warrior test files share, kept once here in namespace WarriorTests: the spell ids of the stances, a unit
/// guid and the Fury and Protection tabs' ids. A file adds what its own bodies need below the last one, in the stack
/// order of the PRs that add them; no mutable object is shared between files.

namespace WarriorTests
{
    // The three stances (Spell.dbc, aura 36 with misc 17, 18 and 19).
    uint32 const BATTLE_STANCE = 2457;
    uint32 const DEFENSIVE_STANCE = 71;
    uint32 const BERSERKER_STANCE = 2458;

    // The guid of the unit of `entry` and `counter`, as a creature carries it.
    inline ObjectGuid UnitGuid(uint32 entry, uint32 counter)
    {
        return ObjectGuid(HIGHGUID_UNIT, entry, counter);
    }

    // The tier-0 rank the Fury staging starts with (Cruelty rank 2, talent 9608 of Talent.dbc tab 815) and the two
    // tier-6 talents a scenario appends to the Fury path (30 points before them).
    uint32 const CRUELTY_RANK_2 = 12852;
    uint32 const TITANS_GRIP = 46917;
    uint32 const SINGLE_MINDED_FURY = 81099;

    // The tier-0 rank the Protection staging starts with (Incite rank 2, talent 10464 of Talent.dbc tab 845) and the
    // last talent of its path, Shockwave (talent 10498, tier 6, 33 points before it).
    uint32 const INCITE_RANK_2 = 50686;
    uint32 const SHOCKWAVE = 46968;
}

#endif
