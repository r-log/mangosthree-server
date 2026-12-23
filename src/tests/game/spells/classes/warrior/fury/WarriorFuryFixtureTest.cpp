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

/// Tests of the Fury services of the staged warrior (Harness/StagedWarriorScenario.h), the parts that need no world:
/// that FuryTalents answers the talent id and rank index of each rank spell in the order named, the first the Fury
/// tier-0 rank's, and an unknown spell as (0, 0), by the same body as ArmsTalents; that FuryPath() holds 30 points by
/// tier (5, 6, 4, 5, 5, 5), each tier at or above five times its index in points before it, with Death Wish before
/// Raging Blow and Raging Blow before Bloodsurge, and no Enrage or Battle Trance rank; that a tier-6 talent can follow
/// it; and that ForceHands arms its two outcomes for the attacker in order, behind the ones armed already, for the roll
/// kind named. Scenario 1910 records the rest on the staged warrior.

#include "support/TestHarness.h"
#include "game/spells/classes/warrior/WarriorTestHelpers.h"
#include "Harness/StagedWarriorScenario.h"
#include "entities/creature/Creature.h"
#include "entities/unit/UnitAuras.h"

#include <cstddef>
#include <utility>
#include <vector>

// The map GetTalentSpellPos reads, as DBCStores.cpp holds it: the test puts the Fury tab's rank spells in it and takes
// them out again.
extern TalentSpellPosMap sTalentSpellPosMap;

namespace
{
    // The staged warrior's statics, which a scenario reaches as a derived class does: the class is never built.
    struct Fixture : Harness::StagedWarriorScenario
    {
        using Harness::StagedWarriorScenario::ArmsTalents;
        using Harness::StagedWarriorScenario::Force;
        using Harness::StagedWarriorScenario::ForceHands;
        using Harness::StagedWarriorScenario::FuryPath;
        using Harness::StagedWarriorScenario::FuryTalents;
    };

    // One talent of the Fury tab as Talent.dbc holds it (the 4.3.4 client data): its id, its tier, its rank spells
    // (rank 1 first) and the talent it needs at its first rank (0 for none).
    struct FuryTalentRow
    {
        uint32 id;
        uint32 tier;
        uint32 ranks;
        uint32 spells[3];
        uint32 prerequisite;
    };

    FuryTalentRow const kFuryTalents[] =
    {
        { 9608,  0, 2, { 12320, 12852, 0 },     0 },        // Cruelty
        { 9610,  0, 3, { 16487, 16489, 16492 }, 0 },        // Blood Craze
        { 9606,  0, 3, { 12322, 85741, 85742 }, 0 },        // Battle Trance
        { 9644,  1, 2, { 20502, 20503, 0 },     0 },        // Executioner
        { 9624,  1, 2, { 12321, 12835, 0 },     0 },        // Booming Voice
        { 11415, 1, 2, { 61216, 61221, 0 },     0 },        // Rude Interruption
        { 9618,  1, 1, { 12323, 0, 0 },         0 },        // Piercing Howl
        { 9636,  2, 3, { 12319, 12971, 12972 }, 0 },        // Flurry
        { 9630,  2, 1, { 12292, 0, 0 },         0 },        // Death Wish
        { 9612,  2, 3, { 12317, 13045, 13046 }, 0 },        // Enrage
        { 11414, 3, 2, { 81913, 81914, 0 },     0 },        // Die by the Sword
        { 11208, 3, 1, { 85288, 0, 0 },         9630 },     // Raging Blow: needs Death Wish
        { 9650,  3, 1, { 29801, 0, 0 },         11208 },    // Rampage: needs Raging Blow
        { 9648,  3, 1, { 60970, 0, 0 },         0 },        // Heroic Fury
        { 9634,  4, 1, { 46910, 0, 0 },         0 },        // Furious Attacks
        { 9642,  4, 2, { 12329, 12950, 0 },     0 },        // Meat Cleaver
        { 10743, 4, 2, { 46908, 46909, 0 },     0 },        // Intensify Rage
        { 9654,  5, 3, { 46913, 46914, 46915 }, 11208 },    // Bloodsurge: needs Raging Blow
        { 10744, 5, 2, { 29888, 29889, 0 },     0 },        // Skirmisher
        { 9658,  6, 1, { 46917, 0, 0 },         0 },        // Titan's Grip
        { 9660,  6, 1, { 81099, 0, 0 },         0 }         // Single-Minded Fury
    };

    // Puts every rank spell of the Fury tab in the map GetTalentSpellPos reads, as the DBC loader does, and takes them
    // out again with the test.
    struct FurySpellPositions
    {
        FurySpellPositions()
        {
            for (FuryTalentRow const& talent : kFuryTalents)
            {
                for (uint32 rank = 0; rank < talent.ranks; ++rank)
                {
                    sTalentSpellPosMap[talent.spells[rank]] = TalentSpellPos(uint16(talent.id), uint8(rank));
                }
            }
        }

        ~FurySpellPositions()
        {
            for (FuryTalentRow const& talent : kFuryTalents)
            {
                for (uint32 rank = 0; rank < talent.ranks; ++rank)
                {
                    sTalentSpellPosMap.erase(talent.spells[rank]);
                }
            }
        }
    };

    FuryTalentRow const* RowOfTalent(uint32 talentId)
    {
        for (FuryTalentRow const& talent : kFuryTalents)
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

    // What the seam hands to the next roll of `kind` by `attacker` at `victim`: true and `outcome`, or false when it
    // declines and the roll draws.
    bool Take(BareCreature const& attacker, BareCreature const& victim, Combat::ForcedRoll kind, Combat::ForcedOutcome& outcome)
    {
        return Combat::TakeForcedOutcome(attacker.GetObjectGuid(), victim.GetObjectGuid(), kind, outcome);
    }
}

TEST(WarriorFuryFixture_FuryTalentsAnswersTheTalentAndRankIndexOfEachRankSpellInItsOrder)
{
    FurySpellPositions const positions;
    std::vector<uint32> const spells = { WarriorTests::CRUELTY_RANK_2, 12292, 16492, 85288 };
    std::vector<std::pair<uint32, uint32> > const pairs = Fixture::FuryTalents(spells);
    CHECK_EQ(pairs.size(), spells.size());
    // Cruelty rank 2 (index 1) of the first tier first, then Death Wish, Blood Craze rank 3 (index 2) and Raging Blow
    CHECK(pairs[0] == std::make_pair(uint32(9608), uint32(1)));
    CHECK(pairs[1] == std::make_pair(uint32(9630), uint32(0)));
    CHECK(pairs[2] == std::make_pair(uint32(9610), uint32(2)));
    CHECK(pairs[3] == std::make_pair(uint32(11208), uint32(0)));

    // the first pair is a talent of the Fury tab's first tier: the stage then makes his primary tree the Fury tab
    FuryTalentRow const* first = RowOfTalent(pairs[0].first);
    CHECK(first != NULL);
    CHECK_EQ(first ? first->tier : 99u, uint32(0));

    // the order is the order named
    std::vector<uint32> const reversed(spells.rbegin(), spells.rend());
    std::vector<std::pair<uint32, uint32> > const back = Fixture::FuryTalents(reversed);
    CHECK_EQ(back.size(), pairs.size());
    for (std::size_t i = 0; i < pairs.size(); ++i)
    {
        CHECK(back[i] == pairs[pairs.size() - 1 - i]);
    }

    // a spell that is no talent's rank answers (0, 0), which the stage refuses as an unknown talent
    std::vector<std::pair<uint32, uint32> > const unknown = Fixture::FuryTalents({ 23881 });
    CHECK_EQ(unknown.size(), std::size_t(1));
    CHECK(unknown[0] == std::make_pair(uint32(0), uint32(0)));
    CHECK(Fixture::FuryTalents(std::vector<uint32>()).empty());

    // the Arms staging's answer is the same body
    CHECK(Fixture::ArmsTalents(spells) == pairs);
    CHECK(Fixture::ArmsTalents({ 23881 }) == unknown);
}

TEST(WarriorFuryFixture_FuryPathHoldsThirtyPointsByTierInTheOrderTheStageTakesThem)
{
    FurySpellPositions const positions;
    std::vector<std::pair<uint32, uint32> > const path = Fixture::FuryTalents(Fixture::FuryPath());
    CHECK_EQ(path.size(), std::size_t(17));
    CHECK(path[0] == std::make_pair(uint32(9608), uint32(1)));
    CHECK_EQ(RowOfTalent(path[0].first) ? RowOfTalent(path[0].first)->tier : 99u, uint32(0));

    uint32 byTier[6] = { 0, 0, 0, 0, 0, 0 };
    uint32 total = 0;
    uint32 lastTier = 0;
    for (std::size_t i = 0; i < path.size(); ++i)
    {
        FuryTalentRow const* talent = RowOfTalent(path[i].first);
        CHECK(talent != NULL);
        if (!talent)
        {
            continue;
        }
        // the rank named is a rank the talent has, and its spell is the one the path names
        CHECK(path[i].second < talent->ranks);
        CHECK_EQ(talent->spells[path[i].second], Fixture::FuryPath()[i]);
        // tiers come in order, and no tier is entered before five times its index in points are spent
        // (Player::LearnTalent)
        CHECK(talent->tier >= lastTier);
        CHECK(total >= talent->tier * 5);
        CHECK(talent->tier <= 5);
        lastTier = talent->tier;
        byTier[talent->tier] += path[i].second + 1;
        total += path[i].second + 1;
    }
    CHECK_EQ(byTier[0], uint32(5));
    CHECK_EQ(byTier[1], uint32(6));
    CHECK_EQ(byTier[2], uint32(4));
    CHECK_EQ(byTier[3], uint32(5));
    CHECK_EQ(byTier[4], uint32(5));
    CHECK_EQ(byTier[5], uint32(5));
    CHECK_EQ(total, uint32(30));

    // a talent comes after the one it needs: Death Wish before Raging Blow, Raging Blow before Rampage and Bloodsurge
    for (std::size_t i = 0; i < path.size(); ++i)
    {
        FuryTalentRow const* talent = RowOfTalent(path[i].first);
        if (!talent || !talent->prerequisite)
        {
            continue;
        }
        bool before = false;
        for (std::size_t j = 0; j < i; ++j)
        {
            before = before || path[j].first == talent->prerequisite;
        }
        CHECK(before);
    }
    bool deathWish = false;
    bool ragingBlow = false;
    bool bloodsurge = false;
    for (std::size_t i = 0; i < path.size(); ++i)
    {
        deathWish = deathWish || path[i].first == 9630;
        ragingBlow = ragingBlow || path[i].first == 11208;
        bloodsurge = bloodsurge || path[i].first == 9654;
    }
    CHECK(deathWish && ragingBlow && bloodsurge);

    // no talent that changes a hit's damage by chance: no Enrage and no Battle Trance
    for (std::size_t i = 0; i < path.size(); ++i)
    {
        CHECK(path[i].first != 9612);
        CHECK(path[i].first != 9606);
    }
}

TEST(WarriorFuryFixture_ATierSixTalentFollowsThePathWithThirtyPointsBeforeIt)
{
    FurySpellPositions const positions;
    for (uint32 spell : { WarriorTests::TITANS_GRIP, WarriorTests::SINGLE_MINDED_FURY })
    {
        std::vector<uint32> spells = Fixture::FuryPath();
        spells.push_back(spell);
        std::vector<std::pair<uint32, uint32> > const pairs = Fixture::FuryTalents(spells);
        CHECK_EQ(pairs.size(), std::size_t(18));
        CHECK(pairs[0] == Fixture::FuryTalents(Fixture::FuryPath())[0]);
        FuryTalentRow const* last = RowOfTalent(pairs.back().first);
        CHECK(last != NULL);
        CHECK_EQ(last ? last->tier : 0u, uint32(6));
        uint32 before = 0;
        for (std::size_t i = 0; i + 1 < pairs.size(); ++i)
        {
            before += pairs[i].second + 1;
        }
        CHECK(before >= (last ? last->tier : 99u) * 5);
        CHECK_EQ(pairs.back().second, uint32(0));
    }
}

TEST(WarriorFuryFixture_ForceHandsArmsTheMainHandsOutcomeFirstAndTheOffHandsSecond)
{
    OutcomeSeam seam;
    BareCreature him;
    him.Be(1, 1);
    BareCreature camel;
    camel.Be(50249, 1);
    BareCreature other;
    other.Be(1, 2);
    Combat::ForcedOutcome outcome = Combat::ForcedOutcome::Block;

    // the special attack's hit roll by default: a hit for the main hand's roll, a miss for the off hand's, then nothing
    Fixture::ForceHands(him, Combat::ForcedOutcome::Hit, Combat::ForcedOutcome::Miss);
    CHECK_EQ(Harness::ForcedOutcomes::Pending(), uint32(2));
    CHECK(!Take(him, camel, Combat::ForcedRoll::WhiteSwing, outcome));
    CHECK(!Take(other, camel, Combat::ForcedRoll::SpecialHit, outcome));
    CHECK(Take(him, camel, Combat::ForcedRoll::SpecialHit, outcome));
    CHECK(outcome == Combat::ForcedOutcome::Hit);
    CHECK(Take(him, camel, Combat::ForcedRoll::SpecialHit, outcome));
    CHECK(outcome == Combat::ForcedOutcome::Miss);
    CHECK(!Take(him, camel, Combat::ForcedRoll::SpecialHit, outcome));
    CHECK_EQ(Harness::ForcedOutcomes::Pending(), uint32(0));

    // two white swings, when the roll kind says so
    Fixture::ForceHands(him, Combat::ForcedOutcome::Dodge, Combat::ForcedOutcome::Crit, Combat::ForcedRoll::WhiteSwing);
    CHECK(!Take(him, camel, Combat::ForcedRoll::SpecialHit, outcome));
    CHECK(Take(him, camel, Combat::ForcedRoll::WhiteSwing, outcome));
    CHECK(outcome == Combat::ForcedOutcome::Dodge);
    CHECK(Take(him, camel, Combat::ForcedRoll::WhiteSwing, outcome));
    CHECK(outcome == Combat::ForcedOutcome::Crit);
    CHECK(!Take(him, camel, Combat::ForcedRoll::WhiteSwing, outcome));
}

TEST(WarriorFuryFixture_ForceHandsKeepsWhatWasArmedBeforeFirstInLine)
{
    OutcomeSeam seam;
    BareCreature him;
    him.Be(1, 1);
    BareCreature camel;
    camel.Be(50249, 1);
    Combat::ForcedOutcome outcome = Combat::ForcedOutcome::Block;

    // an outcome armed for a cast's own roll comes first (Raging Blow's blow), the pair armed behind it
    Fixture::Force(him, Combat::ForcedRoll::SpecialHit, Combat::ForcedOutcome::Hit);
    Fixture::ForceHands(him, Combat::ForcedOutcome::Miss, Combat::ForcedOutcome::Dodge);
    CHECK_EQ(Harness::ForcedOutcomes::Pending(), uint32(3));
    CHECK(Take(him, camel, Combat::ForcedRoll::SpecialHit, outcome));
    CHECK(outcome == Combat::ForcedOutcome::Hit);

    // a cast that rolls once leaves the pair armed; the other kinds' outcomes are not taken by it either
    CHECK_EQ(Harness::ForcedOutcomes::Pending(), uint32(2));
    CHECK(!Take(him, camel, Combat::ForcedRoll::SpecialCrit, outcome));
    CHECK_EQ(Harness::ForcedOutcomes::Pending(), uint32(2));
    Harness::ForcedOutcomes::DropArmed();
    CHECK_EQ(Harness::ForcedOutcomes::Pending(), uint32(0));
    CHECK(!Take(him, camel, Combat::ForcedRoll::SpecialHit, outcome));
}
