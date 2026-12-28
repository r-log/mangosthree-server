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

#include "support/TestHarness.h"

#include "combat/CreatureMana.h"

#include <cmath>

namespace
{
uint32 const PALADIN = 2;
uint32 const MAGE = 8;

bool Near(float value, float expected)
{
    return std::fabs(value - expected) < 0.001f;
}
}

// The ratios are the client's gtRegenMPPerSpt values of the class and level (build 15595).
TEST(CreatureMana_ReadsTheRetailRatesOfPaladins)
{
    CHECK(Near(Combat::CreatureManaPerSecond(PALADIN, 7, 0.018314f), 2.242998f));
    CHECK(Near(Combat::CreatureManaPerSecond(PALADIN, 8, 0.017997f), 2.2041736f));
    CHECK(Near(Combat::CreatureManaPerSecond(PALADIN, 9, 0.017584f), 2.28592f));
    CHECK(Near(Combat::CreatureManaPerSecond(PALADIN, 15, 0.014008f), 2.4957836f));
    CHECK(Near(Combat::CreatureManaPerSecond(PALADIN, 85, 0.003345f), 9.49024f));
}

TEST(CreatureMana_ReadsTheRetailRatesOfMages)
{
    CHECK(Near(Combat::CreatureManaPerSecond(MAGE, 8, 0.017997f), 3.101547f));
    CHECK(Near(Combat::CreatureManaPerSecond(MAGE, 9, 0.017584f), 3.3289073f));
    CHECK(Near(Combat::CreatureManaPerSecond(MAGE, 10, 0.017197f), 3.405006f));
    CHECK(Near(Combat::CreatureManaPerSecond(MAGE, 17, 0.013175f), 5.7581234f));
    CHECK(Near(Combat::CreatureManaPerSecond(MAGE, 85, 0.003345f), 26.126522f));
}

TEST(CreatureMana_EstimatesTheLevelsBetween)
{
    float const at12 = Combat::CreatureManaPerSecond(MAGE, 12, 0.015729f);
    float const at50 = Combat::CreatureManaPerSecond(MAGE, 50, 0.00734f);
    CHECK(at12 > Combat::CreatureManaPerSecond(MAGE, 10, 0.017197f));
    CHECK(at50 > at12);
    CHECK(at50 < Combat::CreatureManaPerSecond(MAGE, 85, 0.003345f));
}

TEST(CreatureMana_HoldsBelowAndAboveTheMeasuredLevels)
{
    float const at1 = Combat::CreatureManaPerSecond(PALADIN, 1, 0.020979f);
    CHECK(at1 > 0.001f);
    CHECK(at1 < Combat::CreatureManaPerSecond(PALADIN, 7, 0.018314f));
    CHECK(Near(Combat::CreatureManaPerSecond(PALADIN, 88, 0.003345f), 9.49024f));
    CHECK(Combat::CreatureManaPerSecond(1, 85, 0.003345f) == 0.0f);
}

TEST(CreatureMana_CarriesTheFractionToTheNextTick)
{
    float carry = 0.0f;
    CHECK(Combat::CarryWholePoints(6.25f, carry) == 6.0f);
    CHECK(Combat::CarryWholePoints(6.25f, carry) == 6.0f);
    CHECK(Combat::CarryWholePoints(6.25f, carry) == 6.0f);
    CHECK(Combat::CarryWholePoints(6.25f, carry) == 7.0f);
    CHECK(Combat::CarryWholePoints(0.0f, carry) == 0.0f);
}
