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

/// Tests of Combat::CreatureAvoidanceAgainstPlayer (combat/MeleeChances.h): the dodge and the parry a creature has
/// against a player's melee attack, by the levels it stands above him: 5.0% at his level, then 5.5, 6.0 and 6.5% dodge
/// and 5.5, 6.0 and 14.0% parry at one, two and three levels, the difference held to 0..3. A chance is unit-tested, not
/// judged by a scenario.

#include "TestHarness.h"
#include "combat/MeleeChances.h"

TEST(WarriorCreatureAvoidance_TheChancesRiseByHalfAPercentAndParryJumpsAtThreeLevels)
{
    // hundredths of a percent, at 0, 1, 2 and 3 levels above the player
    int32 const dodge[4] = { 500, 550, 600, 650 };
    int32 const parry[4] = { 500, 550, 600, 1400 };
    for (int32 levels = 0; levels <= 3; ++levels)
    {
        Combat::CreatureAvoidance const avoidance = Combat::CreatureAvoidanceAgainstPlayer(levels);
        CHECK_EQ(avoidance.dodge, dodge[levels]);
        CHECK_EQ(avoidance.parry, parry[levels]);
    }
}

TEST(WarriorCreatureAvoidance_ADifferenceBelowZeroOrAboveThreeIsHeldToTheEnds)
{
    Combat::CreatureAvoidance const below = Combat::CreatureAvoidanceAgainstPlayer(-5);
    CHECK_EQ(below.dodge, Combat::CREATURE_BASE_AVOIDANCE);
    CHECK_EQ(below.parry, Combat::CREATURE_BASE_AVOIDANCE);
    Combat::CreatureAvoidance const above = Combat::CreatureAvoidanceAgainstPlayer(9);
    CHECK_EQ(above.dodge, 650);
    CHECK_EQ(above.parry, 1400);
}

TEST(WarriorCreatureAvoidance_TheRollTermIsTheBaseMinusTheChance)
{
    // A roll subtracts the term from the creature's own chance of 5.0%: the three levels' parry adds 9.0%.
    CHECK_EQ(Combat::CREATURE_BASE_AVOIDANCE - Combat::CreatureAvoidanceAgainstPlayer(3).parry, -900);
    CHECK_EQ(Combat::CREATURE_BASE_AVOIDANCE - Combat::CreatureAvoidanceAgainstPlayer(1).dodge, -50);
}
