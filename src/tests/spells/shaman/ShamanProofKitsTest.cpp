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

/// Tests of the arithmetic the proof kits (scenarios 1742 to 1745) judge their damage bands by: the ends of a scaled effect
/// as UnitCombat::CalculateSpellDamage reckons them (the table value at the caster's level, the integer of the coefficient times
/// it, the integer spread, the engine's `irand(-spread, spread) / 2` on the base), worked by hand against the client's
/// numbers for three spells at level 85 (the class table's value 1004.4879 for the shaman's row). The kits add his spell
/// power term and his percents through the engine's own UnitCombat::SpellDamageBonusDone; that part is read in the
/// scenarios.

#include "support/TestHarness.h"
#include "Harness/scenarios/shaman/ShamanScenarioHelpers.h"
#include "data/world/ObjectMgr.h"

using Harness::ShamanScenarios::ScaleAtLevel;
using Harness::ShamanScenarios::ScaledEnds;
using Harness::ShamanScenarios::ScaledEndsOf;

namespace
{
    /// The shaman's row of the class table at level 85 (gtSpellScaling, index (7 - 1) x 100 + 84).
    float const kTable85 = 1004.4879f;
}

TEST(ShamanProofKits_LightningBoltAtLevel85RunsFrom719To821)
{
    // Lightning Bolt 403: coefficient 0.767, variance 0.133. 0.767 x 1004.4879 is 770.44 (base 770); 770.44 x 0.133 is
    // 102.5 (spread 102); the roll's half is 51 either way.
    ScaledEnds const ends = ScaledEndsOf(0.767f, 0.133f, kTable85);
    CHECK_EQ(ends.points, 770);
    CHECK_EQ(ends.spread, 102);
    CHECK_EQ(ends.low, 719);
    CHECK_EQ(ends.high, 821);
}

TEST(ShamanProofKits_SearingBoltAtLevel85RunsFrom82To110)
{
    // Searing Bolt 3606: coefficient 0.096, variance 0.3. 0.096 x 1004.4879 is 96.43 (base 96); 96.43 x 0.3 is 28.9
    // (spread 28); the roll's half is 14.
    ScaledEnds const ends = ScaledEndsOf(0.096f, 0.3f, kTable85);
    CHECK_EQ(ends.points, 96);
    CHECK_EQ(ends.spread, 28);
    CHECK_EQ(ends.low, 82);
    CHECK_EQ(ends.high, 110);
}

TEST(ShamanProofKits_FrostbrandAttackHasNoSpreadSoItsBandIsOnePoint)
{
    // Frostbrand Attack 8034, effect 1: coefficient 0.609, no variance. 0.609 x 1004.4879 is 611.73: both ends are 611.
    ScaledEnds const ends = ScaledEndsOf(0.609f, 0.0f, kTable85);
    CHECK_EQ(ends.points, 611);
    CHECK_EQ(ends.spread, 0);
    CHECK_EQ(ends.low, 611);
    CHECK_EQ(ends.high, 611);
}

TEST(ShamanProofKits_AnOddSpreadHalvesTowardZeroOnBothSides)
{
    // A base of 100 and a spread of 5: the engine's `irand(-5, 5) / 2` runs from -2 (-5 / 2 truncates toward zero) to 2.
    ScaledEnds const ends = ScaledEndsOf(1.0f, 0.05f, 100.0f);
    CHECK_EQ(ends.points, 100);
    CHECK_EQ(ends.spread, 5);
    CHECK_EQ(ends.low, 98);
    CHECK_EQ(ends.high, 102);
}

TEST(ShamanProofKits_TheScaleIsLeftAloneAtLevel85AndCutBelowTheRuleLevels)
{
    // Lightning Bolt's cast-time rule (1500 to 2500 ms, full at level 20) and Lightning Shield's orb's nerf rule (full at 80)
    // leave the level 85 value alone.
    CHECK_EQ(int32(ScaleAtLevel(kTable85, 1500, 2500, 20, 1.0f, 0, 85)), 1004);
    CHECK_EQ(int32(ScaleAtLevel(kTable85, 0, 0, 20, 0.5f, 80, 85)), 1004);
    // At level 10 the cast-time rule takes (1500 + 9 x 1000 / 19) / 2500 of a table value of 1004.4879: 793.0.
    CHECK_EQ(int32(ScaleAtLevel(kTable85, 1500, 2500, 20, 1.0f, 0, 10)), 793);
    // A nerf rule with factor 0.5 and level 80 takes (0.5 x 40 / 79 + 0.5) of 1000 at level 41: 753.16.
    CHECK_EQ(int32(ScaleAtLevel(1000.0f, 0, 0, 0, 0.5f, 80, 41)), 753);
}
