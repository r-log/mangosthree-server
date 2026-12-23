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

/// Tests of the forced melee outcome seam (combat/ForcedMeleeOutcome.h): with no source set it answers none and leaves
/// the outcome as it was, whatever chance the roll tells; with a source set, the source's answer reaches the caller,
/// and so does the chance the roll passed (a source that answers for the critical block roll is told it; an ask that
/// passes none is told -1). The source the test sets gives one use per attacker and roll, so a second ask, another
/// attacker's ask and another roll's ask each find none.

#include "support/TestHarness.h"
#include "game/spells/classes/warrior/WarriorTestHelpers.h"
#include "combat/ForcedMeleeOutcome.h"

#include <cstddef>
#include <vector>

namespace
{
    using Combat::ForcedOutcome;
    using Combat::ForcedRoll;

    // One armed outcome: the attacker and the roll it waits for, and what it answers, once.
    struct Armed
    {
        ObjectGuid attacker;
        ForcedRoll roll;
        ForcedOutcome outcome;
        bool used;
    };

    std::vector<Armed> g_armed;

    // The chance every ask told the source, in the order the asks came (an answered ask's and a declined one's alike).
    std::vector<int32> g_chances;

    void Arm(ObjectGuid attacker, ForcedRoll roll, ForcedOutcome outcome)
    {
        Armed const armed = { attacker, roll, outcome, false };
        g_armed.push_back(armed);
    }

    // The test's source: the first unused armed outcome of the attacker and the roll, whatever the victim; it records
    // the chance it was told.
    bool Source(ObjectGuid attacker, ObjectGuid /*victim*/, ForcedRoll roll, ForcedOutcome& outcome, int32 chance)
    {
        g_chances.push_back(chance);
        for (Armed& armed : g_armed)
        {
            if (!armed.used && armed.attacker == attacker && armed.roll == roll)
            {
                armed.used = true;
                outcome = armed.outcome;
                return true;
            }
        }
        return false;
    }

    // Puts the seam back to its start-up state, whatever a check did.
    struct SeamReset
    {
        ~SeamReset()
        {
            Combat::SetForcedOutcomeSource(NULL);
            g_armed.clear();
            g_chances.clear();
        }
    };
}

TEST(WarriorForcedOutcome_AnUnsetSeamAnswersNone)
{
    SeamReset reset;
    Combat::SetForcedOutcomeSource(NULL);
    ObjectGuid const attacker = WarriorTests::UnitGuid(50249, 1);
    ObjectGuid const victim = WarriorTests::UnitGuid(50250, 2);
    ForcedRoll const rolls[] = { ForcedRoll::WhiteSwing, ForcedRoll::SpecialHit, ForcedRoll::SpecialBlock,
                                 ForcedRoll::SpecialCrit, ForcedRoll::CriticalBlock, ForcedRoll::MagicHit,
                                 ForcedRoll::MagicResist, ForcedRoll::PartialResist };
    int32 const chances[] = { -1, 0, 1200, 10000 };
    for (ForcedRoll roll : rolls)
    {
        // the outcome is left as the caller had it, whatever chance the roll tells (and with none told)
        ForcedOutcome outcome = ForcedOutcome::Parry;
        CHECK(!Combat::TakeForcedOutcome(attacker, victim, roll, outcome));
        CHECK(outcome == ForcedOutcome::Parry);
        for (int32 chance : chances)
        {
            CHECK(!Combat::TakeForcedOutcome(attacker, victim, roll, outcome, chance));
            CHECK(outcome == ForcedOutcome::Parry);
        }
    }
}

TEST(WarriorForcedOutcome_ASourceThatAnswersTheCriticalBlockRollIsToldTheChanceItPassed)
{
    SeamReset reset;
    g_armed.clear();
    g_chances.clear();
    ObjectGuid const him = WarriorTests::UnitGuid(50249, 1);
    ObjectGuid const victim = WarriorTests::UnitGuid(50250, 3);
    Arm(him, ForcedRoll::CriticalBlock, ForcedOutcome::Crit);
    Arm(him, ForcedRoll::CriticalBlock, ForcedOutcome::Hit);
    Combat::SetForcedOutcomeSource(&Source);

    // the first ask is told 1200 (the mastery's 12% times 100) and answers the armed critical block
    ForcedOutcome outcome = ForcedOutcome::Hit;
    CHECK(Combat::TakeForcedOutcome(him, victim, ForcedRoll::CriticalBlock, outcome, 1200));
    CHECK(outcome == ForcedOutcome::Crit);
    REQUIRE(g_chances.size() == std::size_t(1));
    CHECK_EQ(g_chances[0], 1200);

    // the second answers the armed plain hit, told 0 (a chance of nothing is still told)
    CHECK(Combat::TakeForcedOutcome(him, victim, ForcedRoll::CriticalBlock, outcome, 0));
    CHECK(outcome == ForcedOutcome::Hit);
    REQUIRE(g_chances.size() == std::size_t(2));
    CHECK_EQ(g_chances[1], 0);

    // the third finds nothing armed: declined, and the source is still told the chance, so that a log can read it
    outcome = ForcedOutcome::Parry;
    CHECK(!Combat::TakeForcedOutcome(him, victim, ForcedRoll::CriticalBlock, outcome, 1200));
    CHECK(outcome == ForcedOutcome::Parry);
    REQUIRE(g_chances.size() == std::size_t(3));
    CHECK_EQ(g_chances[2], 1200);

    // an ask that passes no chance is told -1, "not told"
    Arm(him, ForcedRoll::WhiteSwing, ForcedOutcome::Dodge);
    CHECK(Combat::TakeForcedOutcome(him, victim, ForcedRoll::WhiteSwing, outcome));
    CHECK(outcome == ForcedOutcome::Dodge);
    REQUIRE(g_chances.size() == std::size_t(4));
    CHECK_EQ(g_chances[3], -1);
}

// The one use here is this test's own Source: it proves the seam hands a set source's answer through unchanged, per
// attacker and roll. The harness store (Harness::ForcedOutcomes::Source) is proved by scenario 1800's cleared count.
TEST(WarriorForcedOutcome_ASetSourceGivesOneUsePerAttackerAndRoll)
{
    SeamReset reset;
    g_armed.clear();
    ObjectGuid const him = WarriorTests::UnitGuid(50249, 1);
    ObjectGuid const other = WarriorTests::UnitGuid(50249, 2);
    ObjectGuid const victim = WarriorTests::UnitGuid(50250, 3);
    Arm(him, ForcedRoll::WhiteSwing, ForcedOutcome::Dodge);
    Arm(him, ForcedRoll::SpecialCrit, ForcedOutcome::Crit);
    Combat::SetForcedOutcomeSource(&Source);

    ForcedOutcome outcome = ForcedOutcome::Hit;
    // another attacker's roll is untouched, and so is another roll of his
    CHECK(!Combat::TakeForcedOutcome(other, victim, ForcedRoll::WhiteSwing, outcome));
    CHECK(outcome == ForcedOutcome::Hit);
    CHECK(!Combat::TakeForcedOutcome(him, victim, ForcedRoll::SpecialBlock, outcome));
    CHECK(outcome == ForcedOutcome::Hit);

    // his white swing takes the dodge once
    CHECK(Combat::TakeForcedOutcome(him, victim, ForcedRoll::WhiteSwing, outcome));
    CHECK(outcome == ForcedOutcome::Dodge);
    outcome = ForcedOutcome::Hit;
    CHECK(!Combat::TakeForcedOutcome(him, victim, ForcedRoll::WhiteSwing, outcome));
    CHECK(outcome == ForcedOutcome::Hit);

    // his crit roll takes its crit once, independently of the white swing's use
    CHECK(Combat::TakeForcedOutcome(him, victim, ForcedRoll::SpecialCrit, outcome));
    CHECK(outcome == ForcedOutcome::Crit);
    CHECK(!Combat::TakeForcedOutcome(him, victim, ForcedRoll::SpecialCrit, outcome));

    // unset again: no answer, though an outcome is armed
    Arm(him, ForcedRoll::SpecialHit, ForcedOutcome::Parry);
    Combat::SetForcedOutcomeSource(NULL);
    outcome = ForcedOutcome::Hit;
    CHECK(!Combat::TakeForcedOutcome(him, victim, ForcedRoll::SpecialHit, outcome));
    CHECK(outcome == ForcedOutcome::Hit);
}

TEST(WarriorForcedOutcome_ASourceThatAnswersTheMagicRollsIsToldTheChanceItPassed)
{
    SeamReset reset;
    g_armed.clear();
    g_chances.clear();
    ObjectGuid const him = WarriorTests::UnitGuid(50249, 1);
    ObjectGuid const victim = WarriorTests::UnitGuid(50250, 3);
    Arm(him, ForcedRoll::MagicResist, ForcedOutcome::Resist);
    Arm(him, ForcedRoll::MagicHit, ForcedOutcome::Miss);
    Arm(him, ForcedRoll::PartialResist, ForcedOutcome::Hit);
    Combat::SetForcedOutcomeSource(&Source);

    ForcedOutcome outcome = ForcedOutcome::Hit;
    CHECK(Combat::TakeForcedOutcome(him, victim, ForcedRoll::MagicResist, outcome, 183));
    CHECK(outcome == ForcedOutcome::Resist);
    CHECK(Combat::TakeForcedOutcome(him, victim, ForcedRoll::MagicHit, outcome, 400));
    CHECK(outcome == ForcedOutcome::Miss);
    outcome = ForcedOutcome::Crit;
    CHECK(Combat::TakeForcedOutcome(him, victim, ForcedRoll::PartialResist, outcome, 1417));
    CHECK(outcome == ForcedOutcome::Hit);
    // each was used once
    CHECK(!Combat::TakeForcedOutcome(him, victim, ForcedRoll::MagicResist, outcome, 183));
    REQUIRE(g_chances.size() == std::size_t(4));
    CHECK_EQ(g_chances[0], 183);
    CHECK_EQ(g_chances[1], 400);
    CHECK_EQ(g_chances[2], 1417);
    CHECK_EQ(g_chances[3], 183);
}
