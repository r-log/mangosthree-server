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

/// Tests of the arithmetic the Restoration talent kit (scenario 1750) judges its numbers by, worked by hand against the client's numbers:
/// the casting times under the staged haste rating (432 at 128.057 a percent, level 85) with Purification's flat and Nature's Swiftness'
/// percent, the costs under the talents' percents, Meditation's two regeneration fields, and the band of Healing Wave under Spark of Life's
/// percents and Purification's, with the engine's float truncation written out. The kit reads the same numbers from the client's data and
/// compares them with the engine's own reckoning.

#include "TestHarness.h"
#include "scenarios/shaman/ShamanScenarioHelpers.h"

#include <cmath>
#include <cstdlib>

using Harness::ShamanScenarios::ScaledEnds;
using Harness::ShamanScenarios::ScaledEndsOf;

namespace
{
    /// A percent modifier on a float amount, as SpellModMgr applies it: the percent of the value added.
    float PercentAdded(float value, float percent)
    {
        return value + value * percent / 100.0f;
    }
}

TEST(ShamanRestorationKits_HasteRatingGivesTheCastingTimesAndTheTalentsThePercentsOfTheCosts)
{
    // 432 haste rating at 128.057 a percent (level 85) is 3.3735 percent: Healing Surge's 1500 ms is 1500 / 1.033735 = 1451.0, the 2500 ms
    // of Healing Wave (3000 less Purification's flat 500) is 2418.4; the engine's cast speed field is 1 / 1.033735, and both truncate alike.
    float const percent = 432.0f / 128.057f;
    CHECK(percent > 3.3734f && percent < 3.3736f);
    CHECK_EQ(int32(1500.0 / (1.0 + 432.0 / 128.057 / 100.0)), 1451);
    CHECK_EQ(int32(2500.0 / (1.0 + 432.0 / 128.057 / 100.0)), 2418);
    float const speed = 1.0f / (1.0f + percent / 100.0f);
    CHECK_EQ(int32(1500.0f * speed), 1451);
    CHECK_EQ(int32(2500.0f * speed), 2418);
    // Nature's Swiftness (16188: -100 on the casting time) takes the 2500 to nothing, and the haste leaves it there.
    CHECK_EQ(int32(PercentAdded(2500.0f, -100.0f) * speed), 0);
    // Costs of a base mana of 20000: Healing Wave 9 percent is 1800 and Tidal Focus rank 3's -6 leaves 1692; Cleanse Spirit 14 percent is
    // 2800 and Cleansing Waters rank 2's -40 leaves 1680.
    int32 const baseMana = 20000;
    CHECK_EQ(9 * baseMana / 100, 1800);
    CHECK_EQ(int32(PercentAdded(float(9 * baseMana / 100), -6.0f)), 1692);
    CHECK_EQ(14 * baseMana / 100, 2800);
    CHECK_EQ(int32(PercentAdded(float(14 * baseMana / 100), -40.0f)), 1680);
    // Meditation (95862: 50): with a base of 200, a Spirit part of 120 and no other source, the regeneration field is 200.001 + 120 and the
    // interrupted field 200 + 60, so the gain over the interrupted field without Meditation (200) is half of the Spirit part, which is the
    // regeneration field less 0.001 less that interrupted field.
    float const base = 200.0f;
    float const spirit = 120.0f;
    float const flat = base + 0.001f + spirit;
    float const interrupted = base + spirit * 50 / 100.0f;
    float const without = base;
    CHECK_EQ(int32(std::lround((flat - 0.001f - without) * 1000.0f)), 120000);
    CHECK_EQ(int32(std::lround((interrupted - without) * 1000.0f)), 60000);
}

TEST(ShamanRestorationKits_HealingWaveBandUnderSparkOfLifeAndPurificationByHand)
{
    // Healing Wave 331 at level 85: the scaled effect is 2.989 of the class row of the scaling table (1004.4879): 3002, its variance
    // 0.133 gives a spread of 399, so the roll runs from 3002 - 199 to 3002 + 199: 2803 to 3201.
    ScaledEnds const wave = ScaledEndsOf(2.989f, 0.133f, 1004.4879f);
    CHECK_EQ(wave.points, 3002);
    CHECK_EQ(wave.spread, 399);
    CHECK_EQ(wave.low, 2803);
    CHECK_EQ(wave.high, 3201);
    // 3000 spell power at the effect's coefficient 0.302 is 905 (the engine's float product truncates 905.9999), so the heal before the
    // modifiers runs from 3708 to 4106.
    int32 const share = int32(3000.0f * 0.302f);
    CHECK_EQ(share, 905);
    int32 const low = wave.low + share;
    int32 const high = wave.high + share;
    CHECK_EQ(low, 3708);
    CHECK_EQ(high, 4106);
    // Spark of Life rank 3 (84848: +6 healing done, misc 8) multiplies it by 1.06, Purification (16213: +25 on the heal) adds a quarter:
    // 4913 to 5440 against 4635 to 5132 without Spark of Life, a ratio of 1.06 within the kit's three points and a third of a percent.
    int32 const sparkLow = int32(PercentAdded(float(low) * 1.06f, 25.0f));
    int32 const sparkHigh = int32(PercentAdded(float(high) * 1.06f, 25.0f));
    int32 const plainLow = int32(PercentAdded(float(low), 25.0f));
    int32 const plainHigh = int32(PercentAdded(float(high), 25.0f));
    CHECK_EQ(sparkLow, 4913);
    CHECK_EQ(sparkHigh, 5440);
    CHECK_EQ(plainLow, 4635);
    CHECK_EQ(plainHigh, 5132);
    CHECK(std::abs(sparkLow - plainLow * 106 / 100) <= 3 + plainLow / 300);
    CHECK(std::abs(sparkHigh - plainHigh * 106 / 100) <= 3 + plainHigh / 300);
    // On himself the heal is taken at +15 (84848: misc 127): 5649 to 6256, the band x 1.15 within the same room.
    CHECK_EQ(int32(float(sparkLow) * 1.15f), 5649);
    CHECK_EQ(int32(float(sparkHigh) * 1.15f), 6256);
    CHECK(std::abs(int32(float(sparkLow) * 1.15f) - sparkLow * 115 / 100) <= 3 + sparkLow / 300);
    // Soothing Rains rank 2 (16205, effect 1: +30 on Healing Rain's heal 73921) raises any amount by 30 percent: 4000 reads 5200.
    CHECK_EQ(int32(PercentAdded(4000.0f, 30.0f)), 5200);
}
