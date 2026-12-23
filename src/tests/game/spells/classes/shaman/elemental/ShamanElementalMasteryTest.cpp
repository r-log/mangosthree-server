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

/// Tests of spells/classes/shaman/elemental/ElementalMastery.cpp: the row it registers, in the game's table too, which
/// spells spend the charge, and what the row answers in a context: Continue for Lightning Bolt, Chain Lightning and Lava
/// Burst, Return(false) for a shock, Thunderstorm, an overload copy and an event with no spell, and never Return(true)
/// (the decided path would drop the cast-end event where the charge falls). Scenario 1691 records a shock keeping the
/// charge and a Lightning Bolt spending it.

#include "support/TestHarness.h"
#include "spells/classes/shaman/elemental/ElementalMastery.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/data/SpellMgr.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "game/spells/classes/shaman/ShamanTestHelpers.h"

#include <cstddef>

using namespace ShamanTests;

namespace
{
    uint32 const ELEMENTAL_MASTERY = 16166;

    /// What the check-proc row of Elemental Mastery, run for an event of `procSpell` (0 for none) at the end of a cast,
    /// answers: 1 for Return(true), 0 for Return(false), -1 for Continue.
    int CheckAnswer(SpellHandlerRegistry& registry, uint32 procSpell)
    {
        BareCreature owner;
        owner.Be(50249, 2);
        SpellRowStorage auraStorage;
        SpellEntry const& aura = SpellRow(auraStorage, ELEMENTAL_MASTERY);
        SpellRowStorage eventStorage;
        SpellEntry const* event = procSpell ? &SpellRow(eventStorage, procSpell) : NULL;
        HolderStorage holderStorage;
        CheckProcContext ctx(owner, NULL, aura, AuraHandle(EmptyHolder(holderStorage)), event, PROC_FLAG_SUCCESSFUL_NEGATIVE_SPELL_HIT,
                             PROC_EX_CAST_END, 0);
        SpellHandlerOutcome<bool> const outcome = registry.Dispatch<CheckProcHook>(ELEMENTAL_MASTERY, ctx);
        if (!outcome.IsReturn())
        {
            return -1;
        }
        return outcome.GetValue() ? 1 : 0;
    }
}

TEST(ShamanElementalMastery_TheFileHoldsItsOneRowInTheGame)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Shaman::RegisterElementalMastery(registry), uint32(1));
    CHECK_EQ(registry.Count(), std::size_t(1));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(CheckProcHook::Key), std::size_t(1));
    CHECK(registry.Find<CheckProcHook>(ELEMENTAL_MASTERY) != NULL);
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(game.Find<CheckProcHook>(ELEMENTAL_MASTERY) == registry.Find<CheckProcHook>(ELEMENTAL_MASTERY));
    // The buff (64701) and the glyph (55452) hold no row of the file.
    for (uint32 spellId : { 64701u, 55452u })
    {
        CHECK(registry.Find<CheckProcHook>(spellId) == NULL);
    }
}

TEST(ShamanElementalMastery_OnlyTheThreeBigSpellsSpendTheCharge)
{
    CHECK(Shaman::ElementalMasterySpends(403));
    CHECK(Shaman::ElementalMasterySpends(421));
    CHECK(Shaman::ElementalMasterySpends(51505));
    // The shocks (Earth Shock 8042, Flame Shock 8050, Frost Shock 8056), Thunderstorm (51490), the overload copies and
    // nothing at all spend none.
    for (uint32 spellId : { 8042u, 8050u, 8056u, 51490u, 45284u, 45297u, 77451u, 0u })
    {
        CHECK(!Shaman::ElementalMasterySpends(spellId));
    }
}

TEST(ShamanElementalMastery_TheRowGoesOnForTheThreeSpellsAndRefusesTheRest)
{
    SpellHandlerRegistry registry;
    Shaman::RegisterElementalMastery(registry);
    // Continue, never Return(true): the engine's own mask and cast-end rule still run.
    CHECK_EQ(CheckAnswer(registry, 403), -1);
    CHECK_EQ(CheckAnswer(registry, 421), -1);
    CHECK_EQ(CheckAnswer(registry, 51505), -1);
    // A shock, Thunderstorm, an overload copy and an event with no spell are refused.
    CHECK_EQ(CheckAnswer(registry, 8042), 0);
    CHECK_EQ(CheckAnswer(registry, 51490), 0);
    CHECK_EQ(CheckAnswer(registry, 45284), 0);
    CHECK_EQ(CheckAnswer(registry, 0), 0);
}
