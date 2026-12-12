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

/// Tests of the rage a white swing pays (combat/Rage.h): the amount from the weapon's base attack time with and without
/// Anger Management (aura 213, 25 percent), the off hand's half, the income rate; which outcomes and victim states pay;
/// and the in-combat regeneration tick (Anger Management's 17 per 5 seconds).

#include "TestHarness.h"
#include "spells/warrior/WarriorTestHelpers.h"
#include "Unit.h"
#include "combat/Rage.h"

TEST(WarriorRage_WhiteSwingRageFollowsTheBaseAttackTime)
{
    // 6.5 rage a second of base attack time, in tenths: the two-hander of 3.6 s, the one-hander of 2.6 s, the unarmed
    // and disarmed 2.0 s and the bear's 2.5 s
    CHECK(Combat::WhiteSwingRage(3600, false, 0, 1.0f) == 234);
    CHECK(Combat::WhiteSwingRage(2600, false, 0, 1.0f) == 169);
    CHECK(Combat::WhiteSwingRage(2000, false, 0, 1.0f) == 130);
    CHECK(Combat::WhiteSwingRage(2500, false, 0, 1.0f) == 162);
    // Anger Management: 25 percent more (292.5 and 211.25 and 162.5 and 203.1 fall to the unit below)
    CHECK(Combat::WhiteSwingRage(3600, false, 25, 1.0f) == 292);
    CHECK(Combat::WhiteSwingRage(2600, false, 25, 1.0f) == 211);
    CHECK(Combat::WhiteSwingRage(2000, false, 25, 1.0f) == 162);
    CHECK(Combat::WhiteSwingRage(2500, false, 25, 1.0f) == 203);
}

TEST(WarriorRage_TheOffHandPaysHalfAndTheRateScalesIt)
{
    CHECK(Combat::WhiteSwingRage(2600, true, 0, 1.0f) == 84);
    CHECK(Combat::WhiteSwingRage(2600, true, 25, 1.0f) == 105);
    CHECK(Combat::WhiteSwingRage(2000, true, 0, 1.0f) == 65);
    // the income rate multiplies the amount last
    CHECK(Combat::WhiteSwingRage(3600, false, 0, 2.0f) == 468);
    CHECK(Combat::WhiteSwingRage(2600, true, 0, 2.0f) == 168);
    CHECK(Combat::WhiteSwingRage(3600, false, 0, 0.0f) == 0);
    // a percent that takes everything pays nothing, and none is negative
    CHECK(Combat::WhiteSwingRage(3600, false, -100, 1.0f) == 0);
    CHECK(Combat::WhiteSwingRage(3600, false, -200, 1.0f) == 0);
    CHECK(Combat::WhiteSwingRage(0, false, 25, 1.0f) == 0);
}

TEST(WarriorRage_SwingPaysRageForEveryOutcomeButAMissAndAnEvade)
{
    // a miss pays nothing
    CHECK(!Combat::SwingPaysRage(MELEE_HIT_MISS, VICTIMSTATE_UNAFFECTED));
    // a hit, a crit, a dodge, a parry, a block, a glancing and a crushing blow each pay, whatever the state read
    MeleeHitOutcome const paying[] = { MELEE_HIT_NORMAL, MELEE_HIT_CRIT, MELEE_HIT_DODGE, MELEE_HIT_PARRY, MELEE_HIT_BLOCK,
                                       MELEE_HIT_GLANCING, MELEE_HIT_CRUSHING };
    for (MeleeHitOutcome outcome : paying)
    {
        CHECK(Combat::SwingPaysRage(outcome, VICTIMSTATE_NORMAL));
    }
    CHECK(Combat::SwingPaysRage(MELEE_HIT_DODGE, VICTIMSTATE_DODGE));
    CHECK(Combat::SwingPaysRage(MELEE_HIT_PARRY, VICTIMSTATE_PARRY));
    CHECK(Combat::SwingPaysRage(MELEE_HIT_BLOCK, VICTIMSTATE_BLOCKS));
    // an immune swing leaves the outcome at evade and the state at immune: it pays
    CHECK(Combat::SwingPaysRage(MELEE_HIT_EVADE, VICTIMSTATE_IS_IMMUNE));
    // a swing at an evading victim, and one that never rolled (a dead victim), pay nothing
    CHECK(!Combat::SwingPaysRage(MELEE_HIT_EVADE, VICTIMSTATE_EVADES));
    CHECK(!Combat::SwingPaysRage(MELEE_HIT_EVADE, VICTIMSTATE_UNAFFECTED));
    CHECK(!Combat::SwingPaysRage(MELEE_HIT_NORMAL, VICTIMSTATE_EVADES));
}

TEST(WarriorRage_ASwingWithNoAttackerPaysNothing)
{
    CalcDamageInfo swing;
    swing.attacker = NULL;
    swing.target = NULL;
    swing.attackType = BASE_ATTACK;
    swing.hitOutCome = MELEE_HIT_NORMAL;
    swing.TargetState = VICTIMSTATE_NORMAL;
    CHECK(Combat::SwingRage(swing) == 0);
}

TEST(WarriorRage_TheCombatRegenTickIsTheAuraAmountOverFiveSeconds)
{
    // Anger Management's 17 tenths per 5 seconds: 6.8 over a tick of 2000 ms, which rounds to 7
    CHECK(Combat::RegenTickRage(17, 2000) == 7);
    CHECK(Combat::RegenTickRage(17, 5000) == 17);
    CHECK(Combat::RegenTickRage(17, 1000) == 3);
    // with no such aura, or a negative sum, none
    CHECK(Combat::RegenTickRage(0, 2000) == 0);
    CHECK(Combat::RegenTickRage(-17, 2000) == 0);
    CHECK(Combat::RegenTickRage(17, 0) == 0);
}
