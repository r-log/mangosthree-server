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

/// Tests of spells/classes/shaman/restoration/NaturesGuardian.cpp: the three on-proc rows it registers (one body, in
/// the game's table and the golden too); the fire rule at its edge (a threshold check on the health the hit leaves,
/// not a crossing); the health 31616 gets by rank; and what the row answers when the hit leaves him healthy and for the
/// talent's other effects. A firing hit casts, which a bare creature cannot take: scenario 1726 records the proc, the
/// threat cut and the cooldown.

#include "support/TestHarness.h"
#include "spells/classes/shaman/restoration/NaturesGuardian.h"
#include "spells/SpellCooldownMgr.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/OnProcHook.h"
#include "spells/data/SpellMgr.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "game/spells/classes/shaman/ShamanTestHelpers.h"
#include "support/SpellHandlerGolden.h"
#include "Utilities/WorldClock.h"

#include <cstddef>
#include <cstdint>
#include <utility>
#include <ctime>

using namespace ShamanTests;

namespace
{
    uint32 const NATURES_GUARDIAN_RANKS[] = { 30881, 30883, 30884 };
    uint32 const NATURES_GUARDIAN_HEALTH = 31616;

    /// What the on-proc row of 30884 answers at effect `eff` for a hit of `damage` on `owner` from `attacker`, with the
    /// cooldown store `cooldowns`: 1 for Return(OK), 0 for Return(FAILED), -1 for a body that continues. The stand-in
    /// spell row carries only the id, so the threshold is the spell store's (30 with the data loaded, 0 without): the
    /// hits below leave him far above 30 percent or take more than all his health, so both read the same.
    int ProcAnswer(SpellHandlerRegistry& registry, BareCreature& owner, BareCreature& attacker, SpellEffectIndex eff,
                   uint32 damage, SpellCooldownMgr& cooldowns)
    {
        SpellRowStorage auraStorage;
        SpellEntry const& aura = SpellRow(auraStorage, 30884);
        HolderStorage holderStorage;
        OnProcContext ctx(owner, &attacker, aura, eff, AuraHandle(EmptyHolder(holderStorage)), NULL, PROC_FLAG_TAKEN_ANY_DAMAGE,
                          PROC_EX_NORMAL_HIT, damage, 15, ObjectGuid(), 0, NULL, cooldowns);
        SpellHandlerOutcome<SpellAuraProcResult> const outcome = registry.Dispatch<OnProcHook>(30884, ctx);
        if (!outcome.IsReturn())
        {
            return -1;
        }
        return outcome.GetValue() == SPELL_AURA_PROC_OK ? 1 : 0;
    }
}

TEST(ShamanNaturesGuardian_TheFileHoldsItsThreeRowsInTheGame)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Shaman::RegisterNaturesGuardian(registry), uint32(3));
    CHECK_EQ(registry.Count(), std::size_t(3));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(OnProcHook::Key), std::size_t(3));
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    for (uint32 rank : NATURES_GUARDIAN_RANKS)
    {
        CHECK(registry.Find<OnProcHook>(rank) != NULL);
        CHECK(game.Find<OnProcHook>(rank) == registry.Find<OnProcHook>(rank));
        CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(OnProcHook::Key), rank)));
    }
    // The ranks share one body, and the buff the proc casts holds no row of this file
    CHECK(registry.Find<OnProcHook>(30881) == registry.Find<OnProcHook>(30884));
    CHECK(registry.Find<OnProcHook>(30883) == registry.Find<OnProcHook>(30884));
    CHECK(registry.Find<OnProcHook>(NATURES_GUARDIAN_HEALTH) == NULL);
}

TEST(ShamanNaturesGuardian_TheFireRuleIsAThresholdCheckOnTheHealthTheHitLeaves)
{
    // Maximum 100,000, threshold 30: a hit that leaves 29,999 fires, one that leaves 30,000 does not
    CHECK(Shaman::NaturesGuardianFires(35000, 5001, 100000, 30));
    CHECK(!Shaman::NaturesGuardianFires(35000, 5000, 100000, 30));
    // Not a crossing: a shaman already under the threshold fires on any hit that leaves him there
    CHECK(Shaman::NaturesGuardianFires(20000, 100, 100000, 30));
    // A healthy shaman and a small hit: no
    CHECK(!Shaman::NaturesGuardianFires(100000, 1000, 100000, 30));
    // A hit larger than his health leaves less than 0 and fires; no overflow at the largest numbers
    CHECK(Shaman::NaturesGuardianFires(1000, 5000, 100000, 30));
    CHECK(!Shaman::NaturesGuardianFires(0xFFFFFFFFu, 0, 0xFFFFFFFFu, 30));
    // The share of the maximum is rounded down, as the engine's 3 / 10 was: 30 percent of 10,001 is 3,000
    CHECK(!Shaman::NaturesGuardianFires(3500, 500, 10001, 30));
    CHECK(Shaman::NaturesGuardianFires(3500, 501, 10001, 30));
    // No maximum, no fire
    CHECK(!Shaman::NaturesGuardianFires(0, 100, 0, 30));
}

TEST(ShamanNaturesGuardian_TheHealthIsTheRanksPercentOfTheMaximum)
{
    CHECK_EQ(Shaman::NaturesGuardianHealth(5, 100000), int32(5000));
    CHECK_EQ(Shaman::NaturesGuardianHealth(10, 100000), int32(10000));
    CHECK_EQ(Shaman::NaturesGuardianHealth(15, 100000), int32(15000));
    // Rounded down, and nothing for no percent or no maximum
    CHECK_EQ(Shaman::NaturesGuardianHealth(15, 1239), int32(185));
    CHECK_EQ(Shaman::NaturesGuardianHealth(0, 100000), int32(0));
    CHECK_EQ(Shaman::NaturesGuardianHealth(-5, 100000), int32(0));
    CHECK_EQ(Shaman::NaturesGuardianHealth(15, 0), int32(0));
    // No overflow at the largest maximum
    CHECK_EQ(Shaman::NaturesGuardianHealth(15, 0xFFFFFFFFu), int32(644245094));
    CHECK_EQ(Shaman::NaturesGuardianHealth(100, 0xFFFFFFFFu), INT32_MAX);
}

TEST(ShamanNaturesGuardian_AHitThatLeavesHimHealthyIsAFailedProcWithNothingCast)
{
    SpellHandlerRegistry registry;
    Shaman::RegisterNaturesGuardian(registry);
    BareCreature shaman;
    shaman.Be(50249, 7);
    shaman.BeMaxHealth(100000);
    shaman.SetUInt32Value(UNIT_FIELD_HEALTH, 100000);
    BareCreature attacker;
    attacker.Be(50249, 8);
    SpellCooldownMgr cooldowns;
    CHECK_EQ(ProcAnswer(registry, shaman, attacker, EFFECT_INDEX_0, 1000, cooldowns), 0);
    CHECK(shaman.Auras().GetSpellAuraHolderMap().empty());
    CHECK(attacker.Auras().GetSpellAuraHolderMap().empty());
}

TEST(ShamanNaturesGuardian_TheSecondEffectHoldsTheThresholdAndItsRowContinues)
{
    SpellHandlerRegistry registry;
    Shaman::RegisterNaturesGuardian(registry);
    BareCreature shaman;
    shaman.Be(50249, 7);
    shaman.BeMaxHealth(100000);
    shaman.SetUInt32Value(UNIT_FIELD_HEALTH, 10);
    BareCreature attacker;
    attacker.Be(50249, 8);
    SpellCooldownMgr cooldowns;
    // Effect 1 only holds the threshold and procs nothing: the row continues before it reads the hit, so a hit that
    // takes more than all his health casts nothing here
    CHECK_EQ(ProcAnswer(registry, shaman, attacker, EFFECT_INDEX_1, 1000, cooldowns), -1);
    CHECK_EQ(ProcAnswer(registry, shaman, attacker, EFFECT_INDEX_2, 1000, cooldowns), -1);
    CHECK(shaman.Auras().GetSpellAuraHolderMap().empty());
    CHECK(!cooldowns.HasSpellCooldown(NATURES_GUARDIAN_HEALTH, WorldClock::NowUnixMs()));
}

TEST(ShamanNaturesGuardian_AFiringHitInsideTheCooldownOf31616IsAFailedProcWithNothingCast)
{
    SpellHandlerRegistry registry;
    Shaman::RegisterNaturesGuardian(registry);
    BareCreature shaman;
    shaman.Be(50249, 7);
    shaman.BeMaxHealth(100000);
    shaman.SetUInt32Value(UNIT_FIELD_HEALTH, 10);
    BareCreature attacker;
    attacker.Be(50249, 8);
    SpellCooldownMgr cooldowns;
    cooldowns.AddSpellCooldown(NATURES_GUARDIAN_HEALTH, 0, WorldClock::NowUnixMs() + 30 * 1000);
    // A hit that takes more than all his health fires the rule, and the store holds 31616 on cooldown: the row fails
    // before it cuts any threat or casts anything
    CHECK_EQ(ProcAnswer(registry, shaman, attacker, EFFECT_INDEX_0, 1000, cooldowns), 0);
    CHECK(shaman.Auras().GetSpellAuraHolderMap().empty());
}
