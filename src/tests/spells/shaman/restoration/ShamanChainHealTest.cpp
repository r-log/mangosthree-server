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

/// Tests of the pick of Chain Heal's jumps (Spells::ChainHealNextJump): the lowest health percent among the hurt units
/// within the jump radius and in sight of the unit the jump leaves, only members of his group when the first target is
/// in it, the nearer one on a tie. Scenario 1670 runs the cast.

#include "TestHarness.h"
#include "spells/classes/shaman/restoration/ChainHeal.h"
#include "spells/data/SpellTables.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/shaman/ShamanTestHelpers.h"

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

TEST(ShamanChainHeal_TheJumpTakesTheLowestHealthPercentNotTheNearest)
{
    // 90 percent at 5 yards, 40 percent at 8 yards, 60 percent at 2 yards: the 40 percent one
    std::vector<Spells::ChainHealCandidate> const candidates = { Candidate(90, 100, 5.0f), Candidate(40, 100, 8.0f), Candidate(60, 100, 2.0f) };
    CHECK_EQ(Spells::ChainHealNextJump(candidates), 1);
}

TEST(ShamanChainHeal_APercentIsReadAgainstTheUnitsOwnMaximum)
{
    // 5,000 of 10,000 (50 percent) against 400 of 1,000 (40 percent): the smaller pool is the lower percent
    std::vector<Spells::ChainHealCandidate> const candidates = { Candidate(5000, 10000, 3.0f), Candidate(400, 1000, 9.0f) };
    CHECK_EQ(Spells::ChainHealNextJump(candidates), 1);
}

TEST(ShamanChainHeal_ATieInPercentGoesToTheNearer)
{
    std::vector<Spells::ChainHealCandidate> const candidates = { Candidate(50, 100, 7.0f), Candidate(500, 1000, 4.0f), Candidate(50, 100, 9.0f) };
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
    // The outsider is the lowest percent and the nearest, and not in the group: the group's 40 percent one is taken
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

TEST(ShamanChainHeal_TheFileHoldsItsDoneRowOnChainHealInTheGame)
{
    // Chain Heal's heal-done row (Nature's Blessing on a unit holding the shaman's Earth Shield), on every hit of the chain
    SpellHandlerRegistry registry;
    CHECK_EQ(Shaman::RegisterChainHeal(registry), uint32(1));
    CHECK_EQ(registry.Count(), std::size_t(1));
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
