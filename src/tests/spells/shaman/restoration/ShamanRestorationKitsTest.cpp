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
/// percents and Purification's, with the engine's float truncation written out. This is a helper test: it pins the arithmetic by hand; the
/// kit itself takes its wanted values from the engine's own reckoning (the bands, the cost, the casting time) and the data's numbers.

#include "support/TestHarness.h"
#include "Harness/scenarios/shaman/ShamanScenarioHelpers.h"
#include "data/world/ObjectMgr.h"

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
    // Meditation (95862: 50): the stage's Spirit part is sqrt(Intellect 144) x Spirit 155 x 0.003345 (gtRegenMPPerSpt at 85) = 6.2217 mana a
    // second. With a base of 234.3 and no other source the regeneration field is 234.301 + 6.2217 and the interrupted field 234.3 + 3.11085,
    // so the gain over the interrupted field without Meditation (234.3) is half of the Spirit part, which is the regeneration field less 0.001
    // less that interrupted field. The kit's floor of one mana a second only proves a Spirit part exists.
    float const base = 234.3f;
    float const spirit = std::sqrt(144.0f) * 155.0f * 0.003345f;
    float const flat = base + 0.001f + spirit;
    float const interrupted = base + spirit * 50 / 100.0f;
    float const without = base;
    int32 const part = int32(std::lround((flat - 0.001f - without) * 1000000.0f));
    int32 const gain = int32(std::lround((interrupted - without) * 1000000.0f));
    CHECK(std::abs(part - 6221700) <= 100);
    CHECK(std::abs(gain - 3110850) <= 100);
    CHECK(part > 1000000);
    CHECK(std::abs(gain - part / 2) <= 2000);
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
    // His healing power is 3134 (3000 spell power and 134 of his Intellect and gear): at the effect's coefficient 0.302 the share is 946 (the
    // engine's float product truncates), so the heal before the modifiers runs from 3749 to 4147. The unit is at full health in the acts the
    // kit judges, where Deep Healing's factor is 1.
    int32 const share = int32(3134.0f * 0.302f);
    CHECK_EQ(share, 946);
    int32 const low = wave.low + share;
    int32 const high = wave.high + share;
    CHECK_EQ(low, 3749);
    CHECK_EQ(high, 4147);
    // Spark of Life rank 3 (84848: +6 healing done, misc 8) multiplies it by 1.06, Purification (16213: +25 on the heal) adds a quarter:
    // 4967 to 5494 against 4686 to 5183 without Spark of Life, a ratio of 1.06 within the kit's three points and a third of a percent.
    int32 const sparkLow = int32(PercentAdded(float(low) * 1.06f, 25.0f));
    int32 const sparkHigh = int32(PercentAdded(float(high) * 1.06f, 25.0f));
    int32 const plainLow = int32(PercentAdded(float(low), 25.0f));
    int32 const plainHigh = int32(PercentAdded(float(high), 25.0f));
    CHECK_EQ(sparkLow, 4967);
    CHECK_EQ(sparkHigh, 5494);
    CHECK_EQ(plainLow, 4686);
    CHECK_EQ(plainHigh, 5183);
    CHECK(std::abs(sparkLow - plainLow * 106 / 100) <= 3 + plainLow / 300);
    CHECK(std::abs(sparkHigh - plainHigh * 106 / 100) <= 3 + plainHigh / 300);
    // On himself the heal is taken at +15 (84848: misc 127): 5712 to 6318, the band x 1.15 within the same room.
    CHECK_EQ(int32(float(sparkLow) * 1.15f), 5712);
    CHECK_EQ(int32(float(sparkHigh) * 1.15f), 6318);
    CHECK(std::abs(int32(float(sparkLow) * 1.15f) - sparkLow * 115 / 100) <= 3 + sparkLow / 300);
    // Soothing Rains rank 2 (16205, effect 1: +30 on Healing Rain's heal 73921) adds to Purification's 25 on the same heal (its mask names
    // 73921 too): the modifiers read 125 without it and 155 with it, so 4000 before them is 4000 x 125 / 100 = 5000 and 4000 x 155 / 100
    // = 6200, which is 5000 x 155 / 125.
    CHECK_EQ(int32(PercentAdded(4000.0f, 25.0f)), 5000);
    CHECK_EQ(int32(PercentAdded(4000.0f, 55.0f)), 6200);
    CHECK_EQ(5000 * 155 / 125, 6200);
}
