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

/// Tests of spells/classes/shaman/elemental/ElementalFocus.cpp: the three rows it registers, in the game's table too; the
/// rule that a Clearcasting charge falls at the end of a cast of a spell the discount makes cheaper and nowhere else; the
/// three amounts of Elemental Oath's bonus; the overload copies Elemental Focus refuses, by id; and what the rows do in a
/// context. Scenarios 1681 and 1682 record the charges, the costs and the Oath's damage in play.

#include "support/TestHarness.h"
#include "spells/classes/shaman/elemental/ElementalFocus.h"
#include "spells/hooks/AuraAmountHook.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/data/SpellMgr.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "game/spells/classes/shaman/ShamanTestHelpers.h"

#include <cstddef>

using namespace ShamanTests;

namespace
{
    uint32 const ELEMENTAL_FOCUS = 16164;
    uint32 const CLEARCASTING = 16246;

    /// What the check-proc row of `auraId`, run for an event of `procSpell` (0 for none) with the extra flags `extra`,
    /// answers: 1 for Return(true), 0 for Return(false), -1 for Continue.
    int CheckAnswer(SpellHandlerRegistry& registry, uint32 auraId, uint32 procSpell, uint32 extra)
    {
        BareCreature owner;
        owner.Be(50249, 2);
        SpellRowStorage auraStorage;
        SpellEntry const& aura = SpellRow(auraStorage, auraId);
        SpellRowStorage eventStorage;
        SpellEntry const* event = procSpell ? &SpellRow(eventStorage, procSpell) : NULL;
        HolderStorage holderStorage;
        CheckProcContext ctx(owner, NULL, aura, AuraHandle(EmptyHolder(holderStorage)), event, PROC_FLAG_SUCCESSFUL_NEGATIVE_SPELL_HIT,
                             extra, 100);
        SpellHandlerOutcome<bool> const outcome = registry.Dispatch<CheckProcHook>(auraId, ctx);
        if (!outcome.IsReturn())
        {
            return -1;
        }
        return outcome.GetValue() ? 1 : 0;
    }

    /// What the aura-amount row of Clearcasting makes of an amount of `before` at effect `eff` for a unit holding no Oath.
    int32 AmountAt(SpellHandlerRegistry& registry, SpellEffectIndex eff, int32 before)
    {
        BareCreature shaman;
        shaman.Be(50249, 3);
        SpellRowStorage auraStorage;
        SpellEntry const& aura = SpellRow(auraStorage, CLEARCASTING);
        int32 amount = before;
        AuraAmountContext ctx(&shaman, shaman, aura, eff, amount);
        registry.Dispatch<AuraAmountHook>(CLEARCASTING, ctx);
        return amount;
    }
}

TEST(ShamanElementalFocus_TheFileHoldsItsThreeRowsInTheGame)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Shaman::RegisterElementalFocus(registry), uint32(3));
    CHECK_EQ(registry.Count(), std::size_t(3));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(CheckProcHook::Key), std::size_t(2));
    CHECK_EQ(registry.CountAt(AuraAmountHook::Key), std::size_t(1));
    CHECK(registry.Find<CheckProcHook>(CLEARCASTING) != NULL);
    CHECK(registry.Find<AuraAmountHook>(CLEARCASTING) != NULL);
    CHECK(registry.Find<CheckProcHook>(ELEMENTAL_FOCUS) != NULL);
    // Elemental Focus holds no amount row, and the Oath's ranks hold no row of this file.
    CHECK(registry.Find<AuraAmountHook>(ELEMENTAL_FOCUS) == NULL);
    CHECK(registry.Find<CheckProcHook>(51466) == NULL);
    CHECK(registry.Find<CheckProcHook>(51470) == NULL);
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(game.Find<CheckProcHook>(CLEARCASTING) == registry.Find<CheckProcHook>(CLEARCASTING));
    CHECK(game.Find<AuraAmountHook>(CLEARCASTING) == registry.Find<AuraAmountHook>(CLEARCASTING));
    CHECK(game.Find<CheckProcHook>(ELEMENTAL_FOCUS) == registry.Find<CheckProcHook>(ELEMENTAL_FOCUS));
}

TEST(ShamanElementalFocus_AChargeFallsOnlyAtTheEndOfACastTheDiscountMakesCheaper)
{
    // The end of a cast of a spell the discount reduces: the one charge of the cast.
    CHECK(Shaman::ClearcastingSpends(true, true));
    // The hit of that spell, the end of a cast of a spell with no cost or outside the mask (the engine's own path would
    // spend a charge at the cast end of a spell with no class options), and a hit of such a spell: no charge.
    CHECK(!Shaman::ClearcastingSpends(false, true));
    CHECK(!Shaman::ClearcastingSpends(true, false));
    CHECK(!Shaman::ClearcastingSpends(false, false));
}

TEST(ShamanElementalFocus_TheClearcastingRowRefusesAHitAndAnEventWithNoSpell)
{
    SpellHandlerRegistry registry;
    Shaman::RegisterElementalFocus(registry);
    // A hit, whatever the spell, is refused (Return(false)): a charge falls only at a cast's end.
    CHECK_EQ(CheckAnswer(registry, CLEARCASTING, 403, PROC_EX_NORMAL_HIT), 0);
    CHECK_EQ(CheckAnswer(registry, CLEARCASTING, 51505, PROC_EX_CRITICAL_HIT), 0);
    // An event with no spell is refused at its cast end too.
    CHECK_EQ(CheckAnswer(registry, CLEARCASTING, 0, PROC_EX_CAST_END), 0);
    CHECK_EQ(CheckAnswer(registry, CLEARCASTING, 0, PROC_EX_NORMAL_HIT), 0);
}

TEST(ShamanElementalFocus_TheOathGivesFiveAndTenPercentByRankAndNothingWithoutIt)
{
    // The ranks' own points, as the client's data holds them: 5 for rank 1 (51466), 10 for rank 2 (51470).
    CHECK_EQ(Shaman::ElementalOathBonus(true, false, 5, 10), 5);
    CHECK_EQ(Shaman::ElementalOathBonus(false, true, 5, 10), 10);
    // Both held (a rank taken on the rank before): the higher.
    CHECK_EQ(Shaman::ElementalOathBonus(true, true, 5, 10), 10);
    // None: nothing.
    CHECK_EQ(Shaman::ElementalOathBonus(false, false, 5, 10), 0);
}

TEST(ShamanElementalFocus_OnlyHisOwnOathCountsNotAnotherShamansRaidAura)
{
    // A holder of rank 2 whose caster is himself (a bare holder's caster guid is empty, as is an unnamed creature's guid):
    // his talent.
    BareCreature talented;
    HolderStorage ownStorage;
    talented.HoldAura(51470, EmptyHolder(ownStorage));
    CHECK(Shaman::HoldsOwnOath(talented, 51470));
    CHECK(!Shaman::HoldsOwnOath(talented, 51466));
    // A raid member holding another shaman's rank 2 through its raid aura (effect 0): the holder's caster is not him, so
    // his Clearcasting takes nothing from it, though a holder of the id is on him.
    BareCreature member;
    member.Be(50249, 4);
    HolderStorage foreignStorage;
    member.HoldAura(51470, EmptyHolder(foreignStorage));
    CHECK(member.Auras().HasAura(51470));
    CHECK(!Shaman::HoldsOwnOath(member, 51470));
    CHECK(!Shaman::HoldsOwnOath(member, 51466));
}

TEST(ShamanElementalFocus_TheAmountRowLeavesTheCostEffectAloneAndSetsTheDamageEffects)
{
    SpellHandlerRegistry registry;
    Shaman::RegisterElementalFocus(registry);
    // Effect 0, the cost modifier, keeps its amount; effects 1 and 2 hold the Oath's amount, which is 0 for a shaman
    // holding no rank of it.
    CHECK_EQ(AmountAt(registry, EFFECT_INDEX_0, -40), -40);
    CHECK_EQ(AmountAt(registry, EFFECT_INDEX_1, 0), 0);
    CHECK_EQ(AmountAt(registry, EFFECT_INDEX_2, 0), 0);
    CHECK_EQ(AmountAt(registry, EFFECT_INDEX_1, 7), 0);
    CHECK_EQ(AmountAt(registry, EFFECT_INDEX_2, 7), 0);
}

TEST(ShamanElementalFocus_TheFocusRowRefusesTheThreeOverloadCopiesByIdAndLetsEveryOtherEventGoOn)
{
    // Lightning Bolt's copy (45284), Chain Lightning's (45297) and Lava Burst's (77451) never give Clearcasting.
    for (uint32 spellId : { 45284u, 45297u, 77451u })
    {
        CHECK(!Shaman::ElementalFocusProcs(spellId));
    }
    // The spells themselves, Earthquake, another class's spell and a melee event go on to the engine's row.
    for (uint32 spellId : { 403u, 421u, 51505u, 61882u, 133u, 0u })
    {
        CHECK(Shaman::ElementalFocusProcs(spellId));
    }

    SpellHandlerRegistry registry;
    Shaman::RegisterElementalFocus(registry);
    for (uint32 spellId : { 45284u, 45297u, 77451u })
    {
        CHECK_EQ(CheckAnswer(registry, ELEMENTAL_FOCUS, spellId, PROC_EX_CRITICAL_HIT), 0);
    }
    // Continue for the rest, so that the row's school, flags and crit stay the engine's.
    for (uint32 spellId : { 403u, 421u, 51505u, 0u })
    {
        CHECK_EQ(CheckAnswer(registry, ELEMENTAL_FOCUS, spellId, PROC_EX_CRITICAL_HIT), -1);
    }
}
