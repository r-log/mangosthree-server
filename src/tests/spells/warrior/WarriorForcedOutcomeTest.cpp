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
/// the outcome as it was; with a source set, the source's answer reaches the caller. The source the test sets gives one
/// use per attacker and roll, so a second ask, another attacker's ask and another roll's ask each find none.

#include "TestHarness.h"
#include "spells/warrior/WarriorTestHelpers.h"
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

    void Arm(ObjectGuid attacker, ForcedRoll roll, ForcedOutcome outcome)
    {
        Armed const armed = { attacker, roll, outcome, false };
        g_armed.push_back(armed);
    }

    // The test's source: the first unused armed outcome of the attacker and the roll, whatever the victim.
    bool Source(ObjectGuid attacker, ObjectGuid /*victim*/, ForcedRoll roll, ForcedOutcome& outcome)
    {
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
        }
    };
}

TEST(WarriorForcedOutcome_AnUnsetSeamAnswersNone)
{
    SeamReset reset;
    Combat::SetForcedOutcomeSource(NULL);
    ObjectGuid const attacker = WarriorTests::UnitGuid(50249, 1);
    ObjectGuid const victim = WarriorTests::UnitGuid(50250, 2);
    ForcedRoll const rolls[] = { ForcedRoll::WhiteSwing, ForcedRoll::SpecialHit, ForcedRoll::SpecialBlock, ForcedRoll::SpecialCrit };
    for (ForcedRoll roll : rolls)
    {
        // the outcome is left as the caller had it
        ForcedOutcome outcome = ForcedOutcome::Parry;
        CHECK(!Combat::TakeForcedOutcome(attacker, victim, roll, outcome));
        CHECK(outcome == ForcedOutcome::Parry);
    }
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
