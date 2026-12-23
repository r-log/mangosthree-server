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

/// Tests of the Protection services of the staged warrior (Harness/StagedWarriorScenario.h), the parts that need no
/// world: that ProtectionTalents answers the talent id and rank index of each rank spell in the order named, the first
/// the Protection tier-0 rank's, and an unknown spell as (0, 0), by the same body as ArmsTalents and FuryTalents; that
/// ProtectionPath() holds 34 points by tier (5, 10, 3, 5, 5, 5, 1), each tier at or above five times its index in
/// points before it, with Concussion Blow before Vigilance and Devastate before Sword and Board and Impending Victory,
/// and no Bastion of Defense or Blood and Thunder rank; that a rank can follow it; and that ForceCriticalBlock arms the
/// critical block roll and AskedChance reads back the chance the roll told the seam, from the ask the log is read from.
/// Scenario 1944 records the rest on the staged warrior.

#include "support/TestHarness.h"
#include "game/spells/classes/warrior/WarriorTestHelpers.h"
#include "Harness/StagedWarriorScenario.h"
#include "entities/creature/Creature.h"
#include "entities/unit/UnitAuras.h"

#include <cstddef>
#include <utility>
#include <vector>

// The map GetTalentSpellPos reads, as DBCStores.cpp holds it: the test puts the Protection tab's rank spells in it and
// takes them out again.
extern TalentSpellPosMap sTalentSpellPosMap;

namespace
{
    // The staged warrior's statics, which a scenario reaches as a derived class does: the class is never built.
    struct Fixture : Harness::StagedWarriorScenario
    {
        using Harness::StagedWarriorScenario::ArmsTalents;
        using Harness::StagedWarriorScenario::AskedChance;
        using Harness::StagedWarriorScenario::Force;
        using Harness::StagedWarriorScenario::ForceCriticalBlock;
        using Harness::StagedWarriorScenario::FuryTalents;
        using Harness::StagedWarriorScenario::kChanceNotAsked;
        using Harness::StagedWarriorScenario::ProtectionPath;
        using Harness::StagedWarriorScenario::ProtectionTalents;
    };

    // One talent of the Protection tab as Talent.dbc holds it (the 4.3.4 client data): its id, its tier, its rank
    // spells (rank 1 first) and the talent it needs at its first rank (0 for none).
    struct ProtectionTalentRow
    {
        uint32 id;
        uint32 tier;
        uint32 ranks;
        uint32 spells[3];
        uint32 prerequisite;
    };

    ProtectionTalentRow const kProtectionTalents[] =
    {
        { 10464, 0, 3, { 50685, 50686, 50687 }, 0 },        // Incite
        { 10474, 0, 3, { 12299, 12761, 12762 }, 0 },        // Toughness
        { 10480, 0, 2, { 84614, 84615, 0 },     0 },        // Blood and Thunder
        { 10466, 1, 3, { 12298, 12724, 12725 }, 0 },        // Shield Specialization
        { 10472, 1, 3, { 29598, 84607, 84608 }, 0 },        // Shield Mastery
        { 11170, 1, 2, { 84604, 84621, 0 },     0 },        // Hold the Line
        { 10468, 1, 2, { 12311, 12958, 0 },     0 },        // Gag Order
        { 10482, 2, 1, { 12975, 0, 0 },         0 },        // Last Stand
        { 10478, 2, 1, { 12809, 0, 0 },         0 },        // Concussion Blow
        { 10934, 2, 2, { 29593, 29594, 0 },     0 },        // Bastion of Defense
        { 10494, 2, 1, { 57499, 0, 0 },         0 },        // Warbringer
        { 10470, 3, 2, { 12797, 12799, 0 },     0 },        // Improved Revenge
        { 10486, 3, 1, { 20243, 0, 0 },         0 },        // Devastate
        { 11217, 3, 2, { 80128, 80129, 0 },     10486 },    // Impending Victory: needs Devastate
        { 10488, 4, 2, { 80979, 80980, 0 },     0 },        // Thunderstruck
        { 10492, 4, 1, { 50720, 0, 0 },         10478 },    // Vigilance: needs Concussion Blow
        { 10484, 4, 2, { 86894, 86896, 0 },     0 },        // Heavy Repercussions
        { 10490, 5, 2, { 46945, 46949, 0 },     0 },        // Safeguard
        { 10496, 5, 3, { 46951, 46952, 46953 }, 10486 },    // Sword and Board: needs Devastate
        { 10498, 6, 1, { 46968, 0, 0 },         0 }         // Shockwave
    };

    uint32 const kBloodAndThunder = 10480;
    uint32 const kBastionOfDefense = 10934;
    uint32 const kConcussionBlow = 10478;
    uint32 const kDevastate = 10486;

    // Puts every rank spell of the Protection tab in the map GetTalentSpellPos reads, as the DBC loader does, and takes
    // them out again with the test.
    struct ProtectionSpellPositions
    {
        ProtectionSpellPositions()
        {
            for (ProtectionTalentRow const& talent : kProtectionTalents)
            {
                for (uint32 rank = 0; rank < talent.ranks; ++rank)
                {
                    sTalentSpellPosMap[talent.spells[rank]] = TalentSpellPos(uint16(talent.id), uint8(rank));
                }
            }
        }

        ~ProtectionSpellPositions()
        {
            for (ProtectionTalentRow const& talent : kProtectionTalents)
            {
                for (uint32 rank = 0; rank < talent.ranks; ++rank)
                {
                    sTalentSpellPosMap.erase(talent.spells[rank]);
                }
            }
        }
    };

    ProtectionTalentRow const* RowOfTalent(uint32 talentId)
    {
        for (ProtectionTalentRow const& talent : kProtectionTalents)
        {
            if (talent.id == talentId)
            {
                return &talent;
            }
        }
        return NULL;
    }

    // A creature with its update fields allocated and no world, map, template or AI.
    class BareCreature : public Creature
    {
        public:
            BareCreature()
            {
                _InitValues();
            }

            ~BareCreature()
            {
                Auras().GetSpellAuraHolderMap().clear();
                delete[] m_uint32Values;
                m_uint32Values = NULL;
            }

            // His guid, as a unit of the entry and counter carries it.
            void Be(uint32 entry, uint32 counter)
            {
                SetGuidValue(OBJECT_FIELD_GUID, ObjectGuid(HIGHGUID_UNIT, entry, counter));
                SetUInt32Value(OBJECT_FIELD_ENTRY, entry);
            }
    };

    // The staged warrior's outcome store installed on the seam for the test, and taken off with it.
    struct OutcomeSeam
    {
        OutcomeSeam() { Harness::ForcedOutcomes::Install(); }
        ~OutcomeSeam() { Harness::ForcedOutcomes::Remove(); }
    };

    // What the seam hands to the next roll of `kind` by `attacker` at `victim`, told `chance`: true and `outcome`, or
    // false when it declines and the roll draws.
    bool Take(BareCreature const& attacker, BareCreature const& victim, Combat::ForcedRoll kind,
              Combat::ForcedOutcome& outcome, int32 chance)
    {
        return Combat::TakeForcedOutcome(attacker.GetObjectGuid(), victim.GetObjectGuid(), kind, outcome, chance);
    }
}

TEST(WarriorProtectionFixture_ProtectionTalentsAnswersTheTalentAndRankIndexOfEachRankSpellInItsOrder)
{
    ProtectionSpellPositions const positions;
    std::vector<uint32> const spells = { WarriorTests::INCITE_RANK_2, 12975, 20243, 84615 };
    std::vector<std::pair<uint32, uint32> > const pairs = Fixture::ProtectionTalents(spells);
    REQUIRE(pairs.size() == spells.size());
    // Incite rank 2 (index 1) of the first tier first, then Last Stand, Devastate and Blood and Thunder rank 2 (index
    // 1)
    CHECK(pairs[0] == std::make_pair(uint32(10464), uint32(1)));
    CHECK(pairs[1] == std::make_pair(uint32(10482), uint32(0)));
    CHECK(pairs[2] == std::make_pair(uint32(10486), uint32(0)));
    CHECK(pairs[3] == std::make_pair(uint32(10480), uint32(1)));

    // the first pair is a talent of the Protection tab's first tier: the stage then makes his primary tree the
    // Protection tab (845)
    ProtectionTalentRow const* first = RowOfTalent(pairs[0].first);
    CHECK(first != NULL);
    CHECK_EQ(first ? first->tier : 99u, uint32(0));

    // the order is the order named
    std::vector<uint32> const reversed(spells.rbegin(), spells.rend());
    std::vector<std::pair<uint32, uint32> > const back = Fixture::ProtectionTalents(reversed);
    REQUIRE(back.size() == pairs.size());
    for (std::size_t i = 0; i < pairs.size(); ++i)
    {
        CHECK(back[i] == pairs[pairs.size() - 1 - i]);
    }

    // a spell that is no talent's rank answers (0, 0), which the stage refuses as an unknown talent
    std::vector<std::pair<uint32, uint32> > const unknown = Fixture::ProtectionTalents({ 23922 });
    REQUIRE(unknown.size() == std::size_t(1));
    CHECK(unknown[0] == std::make_pair(uint32(0), uint32(0)));
    CHECK(Fixture::ProtectionTalents(std::vector<uint32>()).empty());

    // the Arms and Fury stagings' answers are the same body
    CHECK(Fixture::ArmsTalents(spells) == pairs);
    CHECK(Fixture::FuryTalents({ 23922 }) == unknown);
}

TEST(WarriorProtectionFixture_ProtectionPathHoldsThirtyFourPointsByTierInTheOrderTheStageTakesThem)
{
    ProtectionSpellPositions const positions;
    std::vector<uint32> const rankSpells = Fixture::ProtectionPath();
    std::vector<std::pair<uint32, uint32> > const path = Fixture::ProtectionTalents(rankSpells);
    REQUIRE(path.size() == std::size_t(18));
    REQUIRE(rankSpells.size() == std::size_t(18));
    // the path starts with Incite rank 2, a tier-0 talent of the Protection tab
    CHECK(path[0] == std::make_pair(uint32(10464), uint32(1)));
    CHECK_EQ(rankSpells[0], WarriorTests::INCITE_RANK_2);
    CHECK_EQ(RowOfTalent(path[0].first) ? RowOfTalent(path[0].first)->tier : 99u, uint32(0));
    CHECK_EQ(rankSpells.back(), WarriorTests::SHOCKWAVE);

    uint32 byTier[7] = { 0, 0, 0, 0, 0, 0, 0 };
    uint32 total = 0;
    uint32 lastTier = 0;
    for (std::size_t i = 0; i < path.size(); ++i)
    {
        ProtectionTalentRow const* talent = RowOfTalent(path[i].first);
        CHECK(talent != NULL);
        if (!talent)
        {
            continue;
        }
        // the rank named is a rank the talent has, and its spell is the one the path names
        CHECK(path[i].second < talent->ranks);
        CHECK_EQ(talent->spells[path[i].second], rankSpells[i]);
        // tiers come in order, and no tier is entered before five times its index in points are spent
        // (Player::LearnTalent)
        CHECK(talent->tier >= lastTier);
        CHECK(total >= talent->tier * 5);
        CHECK(talent->tier <= 6);
        lastTier = talent->tier;
        byTier[talent->tier] += path[i].second + 1;
        total += path[i].second + 1;
    }
    CHECK_EQ(byTier[0], uint32(5));
    CHECK_EQ(byTier[1], uint32(10));
    CHECK_EQ(byTier[2], uint32(3));
    CHECK_EQ(byTier[3], uint32(5));
    CHECK_EQ(byTier[4], uint32(5));
    CHECK_EQ(byTier[5], uint32(5));
    CHECK_EQ(byTier[6], uint32(1));
    CHECK_EQ(total, uint32(34));

    // each tier's points before it: 5, 15, 18, 23, 28, 33, at or above five times its index
    uint32 before = 0;
    for (uint32 tier = 0; tier < 7; ++tier)
    {
        CHECK(before >= tier * 5);
        before += byTier[tier];
    }

    // a talent comes after the one it needs: Concussion Blow before Vigilance, Devastate before Impending Victory and
    // Sword and Board
    bool concussion = false;
    bool devastate = false;
    for (std::size_t i = 0; i < path.size(); ++i)
    {
        ProtectionTalentRow const* talent = RowOfTalent(path[i].first);
        if (talent && talent->prerequisite)
        {
            bool held = false;
            for (std::size_t j = 0; j < i; ++j)
            {
                held = held || path[j].first == talent->prerequisite;
            }
            CHECK(held);
        }
        concussion = concussion || path[i].first == kConcussionBlow;
        devastate = devastate || path[i].first == kDevastate;
    }
    CHECK(concussion && devastate);

    // no talent that changes a hit's damage by chance: no Bastion of Defense and no Blood and Thunder
    for (std::size_t i = 0; i < path.size(); ++i)
    {
        CHECK(path[i].first != kBastionOfDefense);
        CHECK(path[i].first != kBloodAndThunder);
    }
}

TEST(WarriorProtectionFixture_ARankFollowsThePathWithThirtyFourPointsBeforeIt)
{
    ProtectionSpellPositions const positions;
    // a scenario appends Bastion of Defense's last rank or Blood and Thunder's: the path's pairs stay first
    for (uint32 spell : { uint32(29594), uint32(84615) })
    {
        std::vector<uint32> spells = Fixture::ProtectionPath();
        spells.push_back(spell);
        std::vector<std::pair<uint32, uint32> > const pairs = Fixture::ProtectionTalents(spells);
        REQUIRE(pairs.size() == std::size_t(19));
        CHECK(pairs[0] == Fixture::ProtectionTalents(Fixture::ProtectionPath())[0]);
        ProtectionTalentRow const* last = RowOfTalent(pairs.back().first);
        CHECK(last != NULL);
        CHECK_EQ(pairs.back().second, uint32(1));
        uint32 before = 0;
        for (std::size_t i = 0; i + 1 < pairs.size(); ++i)
        {
            before += pairs[i].second + 1;
        }
        CHECK(before >= (last ? last->tier : 99u) * 5);
    }
}

TEST(WarriorProtectionFixture_ForceCriticalBlockArmsTheCriticalBlockRollAndAskedChanceReadsTheChanceItTold)
{
    OutcomeSeam seam;
    BareCreature camel;
    camel.Be(50249, 1);
    BareCreature him;
    him.Be(1, 1);
    BareCreature other;
    other.Be(1, 2);
    Combat::ForcedOutcome outcome = Combat::ForcedOutcome::Block;

    // nothing armed yet: an ask is not logged, and nothing is read
    CHECK(!Take(camel, him, Combat::ForcedRoll::CriticalBlock, outcome, 1200));
    CHECK_EQ(Fixture::AskedChance(camel, Combat::ForcedRoll::CriticalBlock), Fixture::kChanceNotAsked);

    // a critical block armed for the Camel's blocked swing: it answers the roll once, told 1200
    Fixture::ForceCriticalBlock(camel, true);
    CHECK_EQ(Harness::ForcedOutcomes::Pending(), uint32(1));
    CHECK(!Take(other, him, Combat::ForcedRoll::CriticalBlock, outcome, 1200));
    CHECK(Take(camel, him, Combat::ForcedRoll::CriticalBlock, outcome, 1200));
    CHECK(outcome == Combat::ForcedOutcome::Crit);
    CHECK_EQ(Fixture::AskedChance(camel, Combat::ForcedRoll::CriticalBlock), 1200);

    // no critical block armed for the next: the roll answers a plain hit, which the swing reads as none
    Fixture::ForceCriticalBlock(camel, false);
    CHECK(Take(camel, him, Combat::ForcedRoll::CriticalBlock, outcome, 1200));
    CHECK(outcome == Combat::ForcedOutcome::Hit);

    // the free roll after the uses is logged too, told its chance; read from the mark taken before it, and not before
    size_t const mark = Harness::ForcedOutcomes::LogSize();
    CHECK_EQ(Fixture::AskedChance(camel, Combat::ForcedRoll::CriticalBlock, mark), Fixture::kChanceNotAsked);
    outcome = Combat::ForcedOutcome::Parry;
    CHECK(!Take(camel, him, Combat::ForcedRoll::CriticalBlock, outcome, 2400));
    CHECK(outcome == Combat::ForcedOutcome::Parry);
    CHECK_EQ(Fixture::AskedChance(camel, Combat::ForcedRoll::CriticalBlock, mark), 2400);
    CHECK_EQ(Fixture::AskedChance(camel, Combat::ForcedRoll::CriticalBlock), 2400);

    // another attacker's and another kind's reads find none; a roll that told no chance reads -1
    CHECK_EQ(Fixture::AskedChance(other, Combat::ForcedRoll::CriticalBlock), Fixture::kChanceNotAsked);
    CHECK_EQ(Fixture::AskedChance(camel, Combat::ForcedRoll::SpecialBlock), Fixture::kChanceNotAsked);
    Fixture::Force(camel, Combat::ForcedRoll::SpecialBlock, Combat::ForcedOutcome::Block);
    CHECK(Take(camel, him, Combat::ForcedRoll::SpecialBlock, outcome, -1));
    CHECK_EQ(Fixture::AskedChance(camel, Combat::ForcedRoll::SpecialBlock), -1);
    CHECK_EQ(Harness::ForcedOutcomes::Pending(), uint32(0));
}
