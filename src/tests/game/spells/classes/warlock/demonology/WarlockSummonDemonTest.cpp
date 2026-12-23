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

/// Tests of the leaves of the warlock's summon demon (demonology/SummonDemon.cpp).

#include "support/TestHarness.h"
#include "spells/SpellScriptQueries.h"
#include "game/spells/classes/warlock/WarlockTestHelpers.h"

using namespace WarlockTests;

namespace
{
    // Spell Lock, Torment, Blood Pact and Fel Intelligence beside Shadow Bite.
    uint32 const SPELL_LOCK = 19647;

    uint32 const TORMENT = 3716;

    uint32 const BLOOD_PACT = 6307;

    uint32 const FEL_INTELLIGENCE = 54424;
}

TEST(WarlockDemonAbilities_TheFiveDemonSpellsStartOnAutocastAndEveryOtherStartsAsTheRuleSays)
{
    SpellRowStorage storage;
    for (uint32 spellId : { SHADOW_BITE, SPELL_LOCK, TORMENT, BLOOD_PACT, FEL_INTELLIGENCE })
    {
        CHECK_EQ(uint32(Spells::PetSpellAutocastDefault(SpellRow(storage, spellId))), uint32(ACT_ENABLED));
    }

    // Devour Magic and its heal, Sacrifice, Seduction and a hunter pet's Bite (17253): rows with no effect, so no harm
    // and no damage, which the rule leaves off; the table does not name them.
    for (uint32 spellId : { DEVOUR_MAGIC, DEVOUR_MAGIC_HEAL, SACRIFICE, SEDUCTION, 17253u })
    {
        CHECK_EQ(uint32(Spells::PetSpellAutocastDefault(SpellRow(storage, spellId))), uint32(ACT_DISABLED));
    }
}
