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

/// Tests of spells/classes/shaman/restoration/AncestralHealing.cpp: the two rows it registers (an on-proc row on each
/// rank, one body), in the game's table too; the Vigor amount (the rank's share of the heal, the cap, the added share
/// of a Vigor already held); the list of heals that give none (the procs, the totem and Cleansing Waters); and what the
/// rows answer for an event with no victim or no spell. Scenario 1723 records Fortitude and Vigor on the friends in
/// play.

#include "support/TestHarness.h"
#include "spells/classes/shaman/restoration/AncestralHealing.h"
#include "spells/SpellCooldownMgr.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/OnProcHook.h"
#include "spells/data/SpellMgr.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "game/spells/classes/shaman/ShamanTestHelpers.h"

#include <cstddef>
#include <cstdint>

using namespace ShamanTests;

namespace
{
    uint32 const ANCESTRAL_HEALING_RANK_ONE = 16176;
    uint32 const ANCESTRAL_HEALING_RANK_TWO = 16235;

    /// What the on-proc row of `rank` answers at effect `eff` for an event on `victim` (NULL for none) of `procSpell` (0
    /// for none) that was a hit with the extra flags `extra`: 1 for Return(OK), 0 for Return(FAILED), -1 for a body that
    /// continues.
    int ProcAnswer(SpellHandlerRegistry& registry, uint32 rank, BareCreature& owner, BareCreature* victim, SpellEffectIndex eff,
                   uint32 procSpell, uint32 extra)
    {
        SpellRowStorage auraStorage;
        SpellEntry const& aura = SpellRow(auraStorage, rank);
        SpellRowStorage eventStorage;
        SpellEntry const* event = procSpell ? &SpellRow(eventStorage, procSpell) : NULL;
        HolderStorage holderStorage;
        SpellCooldownMgr cooldowns;
        OnProcContext ctx(owner, victim, aura, eff, AuraHandle(EmptyHolder(holderStorage)), event, PROC_FLAG_SUCCESSFUL_POSITIVE_SPELL,
                          extra, 5000, 10, ObjectGuid(), 0, NULL, cooldowns);
        SpellHandlerOutcome<SpellAuraProcResult> const outcome = registry.Dispatch<OnProcHook>(rank, ctx);
        if (!outcome.IsReturn())
        {
            return -1;
        }
        return outcome.GetValue() == SPELL_AURA_PROC_OK ? 1 : 0;
    }
}

TEST(ShamanAncestralHealing_TheFileHoldsItsTwoRowsInTheGame)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Shaman::RegisterAncestralHealing(registry), uint32(2));
    CHECK_EQ(registry.Count(), std::size_t(2));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(OnProcHook::Key), std::size_t(2));
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    for (uint32 rank : { ANCESTRAL_HEALING_RANK_ONE, ANCESTRAL_HEALING_RANK_TWO })
    {
        CHECK(registry.Find<OnProcHook>(rank) != NULL);
        CHECK(game.Find<OnProcHook>(rank) == registry.Find<OnProcHook>(rank));
    }
    // The ranks share one body, and the two buffs the proc casts hold no row of this file.
    CHECK(registry.Find<OnProcHook>(ANCESTRAL_HEALING_RANK_ONE) == registry.Find<OnProcHook>(ANCESTRAL_HEALING_RANK_TWO));
    CHECK(registry.Find<OnProcHook>(16177) == NULL);
    CHECK(registry.Find<OnProcHook>(16236) == NULL);
    CHECK(registry.Find<OnProcHook>(105284) == NULL);
}

TEST(ShamanAncestralHealing_TheVigorAddsTheRanksShareOfTheHealUpToTenPercentOfTheMaximum)
{
    // Rank 2 (10 percent) of a heal of 20,000 on an ally of 100,000 maximum: 2,000; rank 1 (5 percent): 1,000
    CHECK_EQ(Shaman::AncestralVigorAmount(10, 20000, 100000, 0), int32(2000));
    CHECK_EQ(Shaman::AncestralVigorAmount(5, 20000, 100000, 0), int32(1000));
    // The cap, 10 percent of the maximum: a heal of 200,000 at rank 2 would give 20,000 and gives 10,000
    CHECK_EQ(Shaman::AncestralVigorAmount(10, 200000, 100000, 0), int32(10000));
    CHECK_EQ(Shaman::AncestralVigorAmount(5, 400000, 100000, 0), int32(10000));
    // Rounded down
    CHECK_EQ(Shaman::AncestralVigorAmount(10, 1239, 100000, 0), int32(123));
    // It adds: each heal puts its share onto the Vigor held (the retail 4.3.4 sniff, build 15595: 19 of 19 steps add
    // 10.0% of the heal), a share of the heal that follows the first
    CHECK_EQ(Shaman::AncestralVigorAmount(10, 7739, 160000, 773), int32(1546));
    CHECK_EQ(Shaman::AncestralVigorAmount(10, 3683, 160000, 1546), int32(1914));
    CHECK_EQ(Shaman::AncestralVigorAmount(10, 5000, 100000, 2000), int32(2500));
    // The sum is held to the cap too: 10 percent of the maximum
    CHECK_EQ(Shaman::AncestralVigorAmount(10, 50000, 100000, 9000), int32(10000));
    CHECK_EQ(Shaman::AncestralVigorAmount(10, 30000, 10000, 2000), int32(1000));
    // Nothing from nothing: no heal, no rank or no maximum, with no Vigor held
    CHECK_EQ(Shaman::AncestralVigorAmount(10, 0, 100000, 0), int32(0));
    CHECK_EQ(Shaman::AncestralVigorAmount(0, 20000, 100000, 0), int32(0));
    CHECK_EQ(Shaman::AncestralVigorAmount(-10, 20000, 100000, 0), int32(0));
    CHECK_EQ(Shaman::AncestralVigorAmount(10, 20000, 0, 0), int32(0));
    // A held amount of 0 or less adds nothing
    CHECK_EQ(Shaman::AncestralVigorAmount(10, 20000, 100000, -50), int32(2000));
    // No overflow at the largest heal and maximum
    CHECK_EQ(Shaman::AncestralVigorAmount(10, 0xFFFFFFFFu, 0xFFFFFFFFu, 0), int32(429496729));
}

TEST(ShamanAncestralHealing_ThePocsTheTotemAndCleansingWatersGiveNoVigor)
{
    // Earth Shield's heal (379), Earthliving's (51945), Ancestral Awakening's (52752), Healing Stream's heal and aura
    // (52042, 5672) and the two ranks of Cleansing Waters' heal (86958, 86961)
    for (uint32 spellId : { 379u, 51945u, 52752u, 52042u, 5672u, 86958u, 86961u })
    {
        CHECK(!Shaman::AncestralHealingVigorHeal(spellId));
    }
    // The six heals the plan names, Healing Rain's heal and Chain Heal's are the talent's
    for (uint32 spellId : { 331u, 8004u, 77472u, 61295u, 73685u, 1064u, 73921u })
    {
        CHECK(Shaman::AncestralHealingVigorHeal(spellId));
    }
}

TEST(ShamanAncestralHealing_TheRowFailsAnEventWithNoVictimOrNoSpell)
{
    SpellHandlerRegistry registry;
    Shaman::RegisterAncestralHealing(registry);
    BareCreature shaman;
    shaman.Be(50249, 7);
    BareCreature ally;
    ally.Be(50249, 8);

    // No victim: both effects fail, crit or not
    CHECK_EQ(ProcAnswer(registry, ANCESTRAL_HEALING_RANK_TWO, shaman, NULL, EFFECT_INDEX_0, 331, PROC_EX_CRITICAL_HIT), 0);
    CHECK_EQ(ProcAnswer(registry, ANCESTRAL_HEALING_RANK_TWO, shaman, NULL, EFFECT_INDEX_1, 331, PROC_EX_NORMAL_HIT), 0);
    // No spell of the event (a melee event): both fail too
    CHECK_EQ(ProcAnswer(registry, ANCESTRAL_HEALING_RANK_ONE, shaman, &ally, EFFECT_INDEX_0, 0, PROC_EX_CRITICAL_HIT), 0);
    CHECK_EQ(ProcAnswer(registry, ANCESTRAL_HEALING_RANK_ONE, shaman, &ally, EFFECT_INDEX_1, 0, PROC_EX_NORMAL_HIT), 0);
    // A heal that is a proc's gives no Vigor and a heal that did not crit gives no Fortitude, whoever the victim is
    CHECK_EQ(ProcAnswer(registry, ANCESTRAL_HEALING_RANK_TWO, shaman, &ally, EFFECT_INDEX_1, 379, PROC_EX_NORMAL_HIT), 0);
    CHECK_EQ(ProcAnswer(registry, ANCESTRAL_HEALING_RANK_TWO, shaman, &ally, EFFECT_INDEX_0, 331, PROC_EX_NORMAL_HIT), 0);
    CHECK(shaman.Auras().GetSpellAuraHolderMap().empty());
    CHECK(ally.Auras().GetSpellAuraHolderMap().empty());
}

TEST(ShamanAncestralHealing_AHitThatHealedNothingGivesNoVigor)
{
    // Unleash Life's self-buff hit fits Vigor's mask with a heal of 0: the row fails it, so a Vigor held is not refreshed.
    SpellHandlerRegistry registry;
    Shaman::RegisterAncestralHealing(registry);
    BareCreature shaman;
    shaman.Be(50249, 13);
    BareCreature ally;
    ally.Be(50249, 14);
    SpellRowStorage auraStorage;
    SpellEntry const& aura = SpellRow(auraStorage, ANCESTRAL_HEALING_RANK_TWO);
    SpellRowStorage eventStorage;
    SpellEntry const& event = SpellRow(eventStorage, 73685);
    HolderStorage holderStorage;
    SpellCooldownMgr cooldowns;
    OnProcContext ctx(shaman, &ally, aura, EFFECT_INDEX_1, AuraHandle(EmptyHolder(holderStorage)), &event, PROC_FLAG_SUCCESSFUL_POSITIVE_SPELL,
                      PROC_EX_NORMAL_HIT, 0, 10, ObjectGuid(), 0, NULL, cooldowns);
    SpellHandlerOutcome<SpellAuraProcResult> const outcome = registry.Dispatch<OnProcHook>(ANCESTRAL_HEALING_RANK_TWO, ctx);
    CHECK(outcome.IsReturn());
    CHECK(outcome.GetValue() == SPELL_AURA_PROC_FAILED);
    CHECK(shaman.Auras().GetSpellAuraHolderMap().empty());
    CHECK(ally.Auras().GetSpellAuraHolderMap().empty());
}
