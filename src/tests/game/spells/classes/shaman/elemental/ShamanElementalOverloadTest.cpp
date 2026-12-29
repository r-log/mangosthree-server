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

/// Tests of spells/classes/shaman/elemental/ElementalOverload.cpp: the two rows it registers on 77222, in the game's table
/// too; the copy table; the chance, a third of it for Chain Lightning; the check-proc row that admits the hit of the three
/// originals with Return(true) and refuses every other event; and the on-proc row's refusals (effect 1, a spell with no
/// copy, no victim, a lost roll) and its accepted cast. Scenario 1686 records the copies in play.

#include "support/TestHarness.h"
#include "spells/classes/shaman/elemental/ElementalOverload.h"
#include "spells/SpellCooldownMgr.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/OnProcHook.h"
#include "spells/data/SpellMgr.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "game/spells/classes/shaman/ShamanTestHelpers.h"

#include <cstddef>

using namespace ShamanTests;

namespace
{
    uint32 const ELEMENTAL_OVERLOAD = 77222;

    /// What the check-proc row, run at an event of `procSpell` (0 for none) with the extra flags `extra`, answers: 1 for
    /// Return(true), 0 for Return(false), -1 for anything else (a Continue).
    int CheckAnswer(SpellHandlerRegistry& registry, BareCreature& owner, uint32 procSpell, uint32 extra)
    {
        SpellRowStorage auraStorage;
        SpellEntry const& aura = SpellRow(auraStorage, ELEMENTAL_OVERLOAD);
        SpellRowStorage eventStorage;
        SpellEntry const* event = procSpell ? &SpellRow(eventStorage, procSpell) : NULL;
        HolderStorage holderStorage;
        CheckProcContext ctx(owner, NULL, aura, AuraHandle(EmptyHolder(holderStorage)), event,
                             PROC_FLAG_SUCCESSFUL_NEGATIVE_SPELL_HIT, extra, 100);
        SpellHandlerOutcome<bool> const outcome = registry.Dispatch<CheckProcHook>(ELEMENTAL_OVERLOAD, ctx);
        if (!outcome.IsReturn())
        {
            return -1;
        }
        return outcome.GetValue() ? 1 : 0;
    }

    /// What the on-proc row answers at effect `eff` for an event of `procSpell` with a trigger amount of `amount`, on a
    /// victim (`victim`, or none): the engine's result code, or -1 for an answer that is no Return.
    int ProcAnswer(SpellHandlerRegistry& registry, BareCreature& owner, BareCreature* victim, SpellEffectIndex eff,
                   uint32 procSpell, int32 amount)
    {
        SpellRowStorage auraStorage;
        SpellEntry const& aura = SpellRow(auraStorage, ELEMENTAL_OVERLOAD);
        SpellRowStorage eventStorage;
        SpellEntry const* event = procSpell ? &SpellRow(eventStorage, procSpell) : NULL;
        HolderStorage holderStorage;
        SpellCooldownMgr cooldowns;
        OnProcContext ctx(owner, victim, aura, eff, AuraHandle(EmptyHolder(holderStorage)), event,
                          PROC_FLAG_SUCCESSFUL_NEGATIVE_SPELL_HIT, PROC_EX_NORMAL_HIT, 100, amount, ObjectGuid(), 0, NULL,
                          cooldowns);
        SpellHandlerOutcome<SpellAuraProcResult> const outcome = registry.Dispatch<OnProcHook>(ELEMENTAL_OVERLOAD, ctx);
        return outcome.IsReturn() ? int(outcome.GetValue()) : -1;
    }
}

TEST(ShamanElementalOverload_TheFileHoldsItsTwoRowsInTheGame)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Shaman::RegisterElementalOverload(registry), uint32(2));
    CHECK_EQ(registry.Count(), std::size_t(2));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(CheckProcHook::Key), std::size_t(1));
    CHECK_EQ(registry.CountAt(OnProcHook::Key), std::size_t(1));
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(registry.Find<CheckProcHook>(ELEMENTAL_OVERLOAD) != NULL);
    CHECK(registry.Find<OnProcHook>(ELEMENTAL_OVERLOAD) != NULL);
    CHECK(game.Find<CheckProcHook>(ELEMENTAL_OVERLOAD) == registry.Find<CheckProcHook>(ELEMENTAL_OVERLOAD));
    CHECK(game.Find<OnProcHook>(ELEMENTAL_OVERLOAD) == registry.Find<OnProcHook>(ELEMENTAL_OVERLOAD));
}

TEST(ShamanElementalOverload_EachOriginalHasItsCopyAndNoOtherSpellHasOne)
{
    CHECK_EQ(Shaman::OverloadCopyOf(403), uint32(45284));
    CHECK_EQ(Shaman::OverloadCopyOf(421), uint32(45297));
    CHECK_EQ(Shaman::OverloadCopyOf(51505), uint32(77451));
    // The copies make no copy; Earthquake, Flame Shock, Lightning Shield's own damage, no spell and a spell of another
    // class have none.
    for (uint32 spellId : { 45284u, 45297u, 77451u, 61882u, 8050u, 26364u, 0u, 133u })
    {
        CHECK_EQ(Shaman::OverloadCopyOf(spellId), uint32(0));
    }
}

TEST(ShamanElementalOverload_TheChanceIsTheAmountAndAThirdOfItForChainLightning)
{
    CHECK_EQ(Shaman::OverloadChance(105.0f, 403), 105.0f);
    CHECK_EQ(Shaman::OverloadChance(105.0f, 51505), 105.0f);
    CHECK_EQ(Shaman::OverloadChance(105.0f, 421), 35.0f);
    // The mastery's fraction is kept, on the whole amount and on Chain Lightning's third.
    CHECK_EQ(Shaman::OverloadChance(17.5f, 403), 17.5f);
    CHECK_EQ(Shaman::OverloadChance(16.0f, 421), 16.0f / 3.0f);
    CHECK_EQ(Shaman::OverloadChance(0.0f, 421), 0.0f);
    // A spell with no copy rolls nothing.
    for (uint32 spellId : { 45284u, 45297u, 77451u, 61882u, 0u })
    {
        CHECK_EQ(Shaman::OverloadChance(105.0f, spellId), 0.0f);
    }
}

TEST(ShamanElementalOverload_TheCheckRowAnswersTrueForTheHitOfAnOriginalAndFalseForEveryOtherEvent)
{
    SpellHandlerRegistry registry;
    Shaman::RegisterElementalOverload(registry);
    BareCreature owner;
    owner.Be(50249, 2);

    // A hit of each original, a normal hit or a crit: Return(true), the answer that makes the holder decided.
    for (uint32 spellId : { 403u, 421u, 51505u })
    {
        CHECK_EQ(CheckAnswer(registry, owner, spellId, PROC_EX_NORMAL_HIT), 1);
        CHECK_EQ(CheckAnswer(registry, owner, spellId, PROC_EX_CRITICAL_HIT), 1);
        // The end of the cast is refused.
        CHECK_EQ(CheckAnswer(registry, owner, spellId, PROC_EX_CAST_END), 0);
    }
    // The copies, the other shaman spells, a spell of another class and a melee event are refused with Return(false):
    // never a Continue.
    for (uint32 spellId : { 45284u, 45297u, 77451u, 61882u, 8050u, 26364u, 133u, 0u })
    {
        CHECK_EQ(CheckAnswer(registry, owner, spellId, PROC_EX_NORMAL_HIT), 0);
    }
}

TEST(ShamanElementalOverload_TheProcRowRefusesTheSecondEffectAnUnlistedSpellAndAMissingVictim)
{
    SpellHandlerRegistry registry;
    Shaman::RegisterElementalOverload(registry);
    BareCreature owner;
    owner.Be(50249, 2);
    BareCreature victim;
    victim.Be(50249, 3);

    // Effect 1 never procs, whatever the event and the chance.
    CHECK_EQ(ProcAnswer(registry, owner, &victim, EFFECT_INDEX_1, 403, 1000), int(SPELL_AURA_PROC_CANT_TRIGGER));
    CHECK_EQ(ProcAnswer(registry, owner, &victim, EFFECT_INDEX_2, 403, 1000), int(SPELL_AURA_PROC_CANT_TRIGGER));
    // A spell with no copy, and an event with no victim, fail at any chance.
    CHECK_EQ(ProcAnswer(registry, owner, &victim, EFFECT_INDEX_0, 45284, 1000), int(SPELL_AURA_PROC_FAILED));
    CHECK_EQ(ProcAnswer(registry, owner, &victim, EFFECT_INDEX_0, 61882, 1000), int(SPELL_AURA_PROC_FAILED));
    CHECK_EQ(ProcAnswer(registry, owner, &victim, EFFECT_INDEX_0, 0, 1000), int(SPELL_AURA_PROC_FAILED));
    CHECK_EQ(ProcAnswer(registry, owner, NULL, EFFECT_INDEX_0, 403, 1000), int(SPELL_AURA_PROC_FAILED));
}

TEST(ShamanElementalOverload_AMasteryOfNothingNeverRollsAndASureChanceCastsTheCopy)
{
    SpellHandlerRegistry registry;
    Shaman::RegisterElementalOverload(registry);
    BareCreature owner;
    owner.Be(50249, 2);
    BareCreature victim;
    victim.Be(50249, 3);

    // An amount of 0 loses the roll for each original.
    for (uint32 spellId : { 403u, 421u, 51505u })
    {
        CHECK_EQ(ProcAnswer(registry, owner, &victim, EFFECT_INDEX_0, spellId, 0), int(SPELL_AURA_PROC_FAILED));
    }
    // Chain Lightning's third of 0 percent is 0: it never lands. An amount past 100 always lands (the unit's cast of a
    // spell the store lacks returns before it touches a map).
    CHECK_EQ(ProcAnswer(registry, owner, &victim, EFFECT_INDEX_0, 421, 0), int(SPELL_AURA_PROC_FAILED));
    for (uint32 spellId : { 403u, 51505u })
    {
        CHECK_EQ(ProcAnswer(registry, owner, &victim, EFFECT_INDEX_0, spellId, 1000), int(SPELL_AURA_PROC_OK));
    }
    CHECK_EQ(ProcAnswer(registry, owner, &victim, EFFECT_INDEX_0, 421, 1000), int(SPELL_AURA_PROC_OK));
}
