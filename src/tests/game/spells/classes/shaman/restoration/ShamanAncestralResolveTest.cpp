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

/// Tests of spells/classes/shaman/restoration/AncestralResolve.cpp: the two absorb rows it registers (one body, in the
/// game's table and the golden too), the cut (the rank's percent of the remaining damage, rounded down, with its
/// bounds), and what the row does with a blow while the shaman casts nothing: the row always answers Return, so the
/// engine never spends the shield, and it leaves the blow whole. Scenario 1725 records the cut while he casts.

#include "support/TestHarness.h"
#include "spells/classes/shaman/restoration/AncestralResolve.h"
#include "spells/hooks/AbsorbHook.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/OnProcHook.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "game/spells/classes/shaman/ShamanTestHelpers.h"
#include "support/SpellHandlerGolden.h"

#include <cstddef>
#include <cstdint>
#include <utility>

using namespace ShamanTests;

namespace
{
    uint32 const ANCESTRAL_RESOLVE_RANK_ONE = 77829;
    uint32 const ANCESTRAL_RESOLVE_RANK_TWO = 77830;
}

TEST(ShamanAncestralResolve_TheFileHoldsItsTwoAbsorbRowsInTheGame)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Shaman::RegisterAncestralResolve(registry), uint32(2));
    CHECK_EQ(registry.Count(), std::size_t(2));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(AbsorbHook::Key), std::size_t(2));
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    for (uint32 rank : { ANCESTRAL_RESOLVE_RANK_ONE, ANCESTRAL_RESOLVE_RANK_TWO })
    {
        CHECK(registry.Find<AbsorbHook>(rank) != NULL);
        CHECK(game.Find<AbsorbHook>(rank) == registry.Find<AbsorbHook>(rank));
        CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AbsorbHook::Key), rank)));
    }
    // The ranks share one body, and the talent's tier-0 spell is no other key of the file
    CHECK(registry.Find<AbsorbHook>(ANCESTRAL_RESOLVE_RANK_ONE) == registry.Find<AbsorbHook>(ANCESTRAL_RESOLVE_RANK_TWO));
    CHECK(registry.Find<OnProcHook>(ANCESTRAL_RESOLVE_RANK_TWO) == NULL);
}

TEST(ShamanAncestralResolve_TheCutIsTheRanksPercentOfTheRemainingDamageRoundedDown)
{
    // Rank 2 (10 percent) of a hit of 20,000: 2,000; rank 1 (5 percent): 1,000
    CHECK_EQ(Shaman::AncestralResolveCut(20000, 10), int32(2000));
    CHECK_EQ(Shaman::AncestralResolveCut(20000, 5), int32(1000));
    // Rounded down: 10 percent of 1,239 is 123 and 5 percent of 19 is 0
    CHECK_EQ(Shaman::AncestralResolveCut(1239, 10), int32(123));
    CHECK_EQ(Shaman::AncestralResolveCut(19, 5), int32(0));
    // The least that is cut: 5 percent of 20 is 1
    CHECK_EQ(Shaman::AncestralResolveCut(20, 5), int32(1));
}

TEST(ShamanAncestralResolve_TheCutHasItsBoundsAndNeverOverflows)
{
    // Nothing from no damage, a negative remainder or no percent
    CHECK_EQ(Shaman::AncestralResolveCut(0, 10), int32(0));
    CHECK_EQ(Shaman::AncestralResolveCut(-5, 10), int32(0));
    CHECK_EQ(Shaman::AncestralResolveCut(20000, 0), int32(0));
    CHECK_EQ(Shaman::AncestralResolveCut(20000, -10), int32(0));
    // A percent of 100 or more takes the whole hit and never more
    CHECK_EQ(Shaman::AncestralResolveCut(20000, 100), int32(20000));
    CHECK_EQ(Shaman::AncestralResolveCut(20000, 250), int32(20000));
    // No overflow at the largest hit
    CHECK_EQ(Shaman::AncestralResolveCut(INT32_MAX, 10), int32(214748364));
}

TEST(ShamanAncestralResolve_ABlowWhileHeCastsNothingIsLeftWholeAndTheShieldIsNeverSpent)
{
    SpellHandlerRegistry registry;
    Shaman::RegisterAncestralResolve(registry);
    BareCreature shaman;
    shaman.Be(50249, 7);
    BareCreature attacker;
    attacker.Be(50249, 8);
    for (uint32 rank : { ANCESTRAL_RESOLVE_RANK_ONE, ANCESTRAL_RESOLVE_RANK_TWO })
    {
        SpellRowStorage spellStorage;
        SpellEntry const& spell = SpellRow(spellStorage, rank);
        HolderStorage holderStorage;
        int32 remaining = 8000;
        int32 absorb = 10;
        uint32 reflectSpell = 0;
        int32 reflectDamage = 0;
        Aura* reflectAura = NULL;
        AbsorbContext ctx(shaman, attacker, spell, EFFECT_INDEX_0, AuraHandle(EmptyHolder(holderStorage)), remaining,
                          absorb, false, reflectSpell, reflectDamage, reflectAura);
        // Return: the engine skips the shield's spending; nothing is cut and the shield's points stay
        CHECK(registry.Dispatch<AbsorbHook>(rank, ctx).IsReturn());
        CHECK_EQ(remaining, int32(8000));
        CHECK_EQ(absorb, int32(10));
        CHECK_EQ(reflectSpell, uint32(0));
    }
}
