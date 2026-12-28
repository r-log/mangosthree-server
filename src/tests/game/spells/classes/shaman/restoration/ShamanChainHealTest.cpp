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

/// Tests of the pick of Chain Heal's jumps (Spells::ChainHealNextJump): the most missing health among the hurt units
/// within the jump radius and in sight of the unit the jump leaves, only members of his group when the first target is
/// in it, the nearer one on a tie; and Riptide's bonus (the multiplier
/// leaf and the done row's cast word). Scenarios 1670 and 1736 run the casts.

#include "support/TestHarness.h"
#include "spells/classes/shaman/restoration/ChainHeal.h"
#include "spells/data/tables/TargetingTables.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "game/spells/classes/shaman/ShamanTestHelpers.h"
#include "spells/hooks/DamageDoneHook.h"
#include "spells/hooks/EffectValueHook.h"

#include <cstddef>
#include <vector>

using namespace ShamanTests;

namespace
{
    /// A candidate at `health` of `maxHealth`, `distance` yards from the unit the jump leaves, in the group, within the
    /// jump radius and in sight.
    Spells::ChainHealCandidate Candidate(uint32 health, uint32 maxHealth, float distance)
    {
        Spells::ChainHealCandidate row;
        row.health = health;
        row.maxHealth = maxHealth;
        row.inGroup = true;
        row.withinJump = true;
        row.inSight = true;
        row.distance = distance;
        return row;
    }
}

TEST(ShamanChainHeal_TheJumpTakesTheMostMissingHealthNotTheNearest)
{
    // 10, 60 and 40 missing at 5, 8 and 2 yards: the one missing 60
    std::vector<Spells::ChainHealCandidate> const candidates = { Candidate(90, 100, 5.0f), Candidate(40, 100, 8.0f), Candidate(60, 100, 2.0f) };
    CHECK_EQ(Spells::ChainHealNextJump(candidates), 1);
}

TEST(ShamanChainHeal_MissingHealthIsAbsoluteNotAPercent)
{
    // 5,000 of 10,000 (50 percent, 5,000 missing) against 400 of 1,000 (40 percent, 600 missing): the bigger pool
    // misses more, though its percent is the higher
    std::vector<Spells::ChainHealCandidate> const candidates = { Candidate(5000, 10000, 3.0f), Candidate(400, 1000, 9.0f) };
    CHECK_EQ(Spells::ChainHealNextJump(candidates), 0);
}

TEST(ShamanChainHeal_ATieInMissingHealthGoesToTheNearer)
{
    // 50, 50 and 50 missing at 7, 4 and 9 yards
    std::vector<Spells::ChainHealCandidate> const candidates = { Candidate(50, 100, 7.0f), Candidate(950, 1000, 4.0f), Candidate(50, 100, 9.0f) };
    CHECK_EQ(Spells::ChainHealNextJump(candidates), 1);
}

TEST(ShamanChainHeal_AUnitAtFullHealthOrWithNoMaximumIsNeverPicked)
{
    std::vector<Spells::ChainHealCandidate> candidates = { Candidate(100, 100, 1.0f), Candidate(0, 0, 1.0f), Candidate(99, 100, 9.0f) };
    CHECK_EQ(Spells::ChainHealNextJump(candidates), 2);

    candidates.pop_back();
    CHECK_EQ(Spells::ChainHealNextJump(candidates), -1);
}

TEST(ShamanChainHeal_OnlyHisGroupIsPickedWhenTheFirstTargetIsInIt)
{
    // The outsider misses the most and is the nearest, and is not in the group: the group's one missing 60 is taken
    std::vector<Spells::ChainHealCandidate> candidates = { Candidate(20, 100, 6.0f), Candidate(40, 100, 8.0f), Candidate(90, 100, 5.0f) };
    candidates[0].inGroup = false;
    CHECK_EQ(Spells::ChainHealNextJump(candidates), 1);

    // With nobody of the group left, no jump
    candidates[1].inGroup = false;
    candidates[2].inGroup = false;
    CHECK_EQ(Spells::ChainHealNextJump(candidates), -1);
}

TEST(ShamanChainHeal_AUnitOutOfReachOrOutOfSightIsNeverPicked)
{
    std::vector<Spells::ChainHealCandidate> candidates = { Candidate(10, 100, 3.0f), Candidate(20, 100, 4.0f), Candidate(80, 100, 9.0f) };
    candidates[0].withinJump = false;
    candidates[1].inSight = false;
    CHECK_EQ(Spells::ChainHealNextJump(candidates), 2);

    candidates[2].inSight = false;
    CHECK_EQ(Spells::ChainHealNextJump(candidates), -1);
}

TEST(ShamanChainHeal_NoCandidatesIsNoJump)
{
    CHECK_EQ(Spells::ChainHealNextJump(std::vector<Spells::ChainHealCandidate>()), -1);
}

TEST(ShamanChainHeal_RiptideAddsItsPercentToEveryHitOfAChainThatConsumedIt)
{
    CHECK(Shaman::RiptideChainHealMultiplier(true, 25) == 1.25f);
    CHECK(Shaman::RiptideChainHealMultiplier(false, 25) == 1.0f);
    CHECK(Shaman::RiptideChainHealMultiplier(true, 0) == 1.0f);
    CHECK(Shaman::RiptideChainHealMultiplier(true, -5) == 1.0f);
}

TEST(ShamanChainHeal_TheFileHoldsItsRowsOnChainHealInTheGame)
{
    // Chain Heal's effect-value row (one roll a cast) and its heal-done row (Riptide's bonus, Nature's Blessing on a unit
    // holding the shaman's Earth Shield), on every hit of the chain
    SpellHandlerRegistry registry;
    CHECK_EQ(Shaman::RegisterChainHeal(registry), uint32(2));
    CHECK_EQ(registry.Count(), std::size_t(2));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK(registry.Find<DamageDoneHook>(1064) != NULL);
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(game.Find<DamageDoneHook>(1064) == registry.Find<DamageDoneHook>(1064));
}

TEST(ShamanChainHeal_TheDoneRowLeavesACasterWithNoRankAlone)
{
    SpellHandlerRegistry registry;
    Shaman::RegisterChainHeal(registry);
    BareCreature caster;
    caster.Be(50249, 4);
    BareCreature victim;
    victim.Be(50249, 5);
    SpellRowStorage storage;
    SpellEntry const& heal = SpellRow(storage, 1064);
    float done = 1.5f;
    DamageDoneContext ctx(caster, victim, heal, HEAL, done);
    CHECK(registry.Dispatch<DamageDoneHook>(1064, ctx).IsContinue());
    CHECK(done == 1.5f);
}

TEST(ShamanChainHeal_TheFirstHitOfACastFindsNoRiptideAndKeepsItsWord)
{
    SpellHandlerRegistry registry;
    Shaman::RegisterChainHeal(registry);
    BareCreature caster;
    caster.Be(50249, 4);
    BareCreature victim;
    victim.Be(50249, 5);
    SpellRowStorage storage;
    SpellEntry const& heal = SpellRow(storage, 1064);

    // A cast's first hit, on a victim holding no Riptide of his: the word becomes 2 (no Riptide), nothing changes
    int32 word = 0;
    float done = 1.5f;
    DamageDoneContext first(caster, victim, heal, HEAL, done, &word);
    CHECK(registry.Dispatch<DamageDoneHook>(1064, first).IsContinue());
    CHECK_EQ(word, 2);
    CHECK(done == 1.5f);

    // A jump of that cast reads the word and finds it set
    DamageDoneContext jump(caster, victim, heal, HEAL, done, &word);
    CHECK(registry.Dispatch<DamageDoneHook>(1064, jump).IsContinue());
    CHECK_EQ(word, 2);
    CHECK(done == 1.5f);
}

TEST(ShamanChainHeal_ACallWithNoCastLeavesNoWordAndConsumesNothing)
{
    SpellHandlerRegistry registry;
    Shaman::RegisterChainHeal(registry);
    BareCreature caster;
    caster.Be(50249, 4);
    BareCreature victim;
    victim.Be(50249, 5);
    SpellRowStorage storage;
    SpellEntry const& heal = SpellRow(storage, 1064);
    float done = 1.5f;
    DamageDoneContext ctx(caster, victim, heal, HEAL, done);
    CHECK(registry.Dispatch<DamageDoneHook>(1064, ctx).IsContinue());
    CHECK_EQ(ctx.CastWord(), 0);
    CHECK(done == 1.5f);
}

TEST(ShamanChainHeal_EveryJumpHealsFromTheFirstHitsRoll)
{
    SpellHandlerRegistry registry;
    Shaman::RegisterChainHeal(registry);
    BareCreature caster;
    caster.Be(50249, 4);
    BareCreature victim;
    victim.Be(50249, 5);
    SpellRowStorage storage;
    SpellEntry const& heal = SpellRow(storage, 1064);

    // the first hit rolled 1000 and keeps it; the next rolls 1040 and 990 are thrown away
    int32 word = 0;
    int32 first = 1000;
    EffectValueContext primary(caster, &victim, heal, EFFECT_INDEX_0, first, NULL, &word);
    registry.Dispatch<EffectValueHook>(1064, primary);
    float done = 1.0f;
    DamageDoneContext primaryDone(caster, victim, heal, HEAL, done, &word);
    registry.Dispatch<DamageDoneHook>(1064, primaryDone);
    int32 second = 1040;
    EffectValueContext jump(caster, &victim, heal, EFFECT_INDEX_0, second, NULL, &word);
    registry.Dispatch<EffectValueHook>(1064, jump);
    int32 third = 990;
    EffectValueContext last(caster, &victim, heal, EFFECT_INDEX_0, third, NULL, &word);
    registry.Dispatch<EffectValueHook>(1064, last);

    CHECK_EQ(first, 1000);
    CHECK_EQ(second, 1000);
    CHECK_EQ(third, 1000);
}
