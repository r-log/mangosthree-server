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

/**
 * @file FishingRulesTest.cpp
 * @brief The junk a fisher below the water's skill brings up, and the catches a point of fishing skill takes.
 */

#include "support/TestHarness.h"
#include "data/stores/FishingRules.h"

#include <cmath>

namespace
{
    /// The mean number of catches a point takes: each catch brings it with `chance`, the `atMost`-th for certain.
    double Average(uint32 skill)
    {
        FishingRules::SkillUp const up = FishingRules::SkillUpAt(skill);
        double average = 0.0, stillWithout = 1.0;
        for (uint32 i = 0; i < up.atMost; ++i)
        {
            average += stillWithout;
            stillWithout *= 1.0 - up.chance;
        }
        return average;
    }

    bool Within(double value, double expected, double by) { return std::fabs(value - expected) <= by; }
}

TEST(FishingCatchChanceIsTheSquaredShareOfTheNoJunkSkill)
{
    // Tanaris gives no junk from 300 (row 205): half the skill, a quarter of the catches
    CHECK_EQ(FishingRules::NoJunkSkill(205), 300);
    CHECK(Within(FishingRules::CatchChance(1, 205), 0.0, 0.001));
    CHECK(Within(FishingRules::CatchChance(75, 205), 0.0625, 0.001));
    CHECK(Within(FishingRules::CatchChance(150, 205), 0.25, 0.001));
    CHECK(Within(FishingRules::CatchChance(260, 205), 0.751, 0.001));
    CHECK(Within(FishingRules::CatchChance(300, 205), 1.0, 0.001));
    CHECK(Within(FishingRules::CatchChance(525, 205), 1.0, 0.001));
    // a water that asks nothing gives no junk at skill 1
    CHECK_EQ(FishingRules::NoJunkSkill(-94), 1);
    CHECK(Within(FishingRules::CatchChance(1, -94), 1.0, 0.001));
}

TEST(FishingSkillTakesTheCatchesOfEachBand)
{
    CHECK(Within(Average(1), 1.0, 0.01));
    CHECK(Within(Average(99), 1.0, 0.01));
    CHECK(Within(Average(100), 1.6, 0.01));
    CHECK(Within(Average(200), 1.9, 0.01));
    CHECK(Within(Average(300), 3.6, 0.01));
    CHECK(Within(Average(450), 5.5, 0.02));
    CHECK_EQ(FishingRules::SkillUpAt(299).atMost, 2u);
    CHECK_EQ(FishingRules::SkillUpAt(449).atMost, 8u);
    CHECK_EQ(FishingRules::SkillUpAt(524).atMost, 13u);

    double catches = 0.0;
    for (uint32 skill = 1; skill < 525; ++skill)
    {
        catches += Average(skill);
    }
    CHECK(Within(catches, 1400.0, 10.0));
}
