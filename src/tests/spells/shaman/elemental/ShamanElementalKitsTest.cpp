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

/// Tests of the arithmetic the Elemental kits (scenarios 1746 and 1747) judge their damage bands by, worked by hand against the
/// client's numbers for a level 85 shaman at 3000 spell power: the scaled effect (the shaman's row of the class table at level 85,
/// 1004.4879), his spell power times the effect's coefficient with the talent's points added, the damage-done percent, the added
/// modifier percents, and the crit rule of Elemental Fury and Lava Flows. The kits read the same numbers from the client's data and
/// compare them with the engine's own reckoning through the unit's done-damage path; the arithmetic is kept here with the steps of
/// the engine's float truncation written out.

#include "support/TestHarness.h"
#include "Harness/scenarios/shaman/ShamanScenarioHelpers.h"
#include "data/world/ObjectMgr.h"

using Harness::ShamanScenarios::ScaledEnds;
using Harness::ShamanScenarios::ScaledEndsOf;

namespace
{
    /// The shaman's row of the class table at level 85 (gtSpellScaling, index (7 - 1) x 100 + 84).
    float const kTable85 = 1004.4879f;

    /// His spell power term: the spell power times the effect's coefficient with the talent's points added to the percent, as
    /// UnitCombat::SpellBonusWithCoeffs reckons it (the coefficient as a percent, the flat modifier added, back, then truncated).
    int32 PowerShare(int32 power, float coefficient, int32 plus)
    {
        float percent = coefficient * 100.0f;
        percent += float(plus);
        percent /= 100.0f;
        return int32(float(power) * percent);
    }

    /// One end of a band: the scaled base and the spell power term through the damage-done percent, then the added modifier percents.
    int32 BandEnd(int32 base, int32 share, int32 donePercent, int32 addedPercent)
    {
        float const done = (100.0f + float(donePercent)) / 100.0f;
        float const added = (100.0f + float(addedPercent)) / 100.0f;
        return int32((float(base + share) * done) * added);
    }

    /// The damage and the crit bonus the engine adds: half the damage, with the added crit modifier percents on it.
    int32 CritTotal(int32 damage, int32 critPercent)
    {
        int32 bonus = damage / 2;
        bonus = int32(float(bonus) * (100.0f + float(critPercent)) / 100.0f);
        return damage + bonus;
    }
}

TEST(ShamanElementalKits_LightningBoltUnderConcussionPrecisionAndShamanismRunsFrom4302To4414)
{
    // Lightning Bolt 403: base 770, spread 102, so 719 to 821. His Nature spell power is 3000 and the coefficient 0.714 gains
    // Shamanism's 36 points: 3000 x 1.074 is 3222. Elemental Precision adds 3 percent of the damage done (aura 79 on the three schools)
    // and Concussion 6 on the damage operation (the two multiply: 1.03 x 1.06): (719 + 3222) x 1.03 x 1.06 is 4302.78 and
    // (821 + 3222) x 1.03 x 1.06 is 4414.15.
    ScaledEnds const ends = ScaledEndsOf(0.767f, 0.133f, kTable85);
    CHECK_EQ(ends.low, 719);
    CHECK_EQ(ends.high, 821);
    int32 const share = PowerShare(3000, 0.714f, 36);
    CHECK_EQ(share, 3222);
    CHECK_EQ(BandEnd(ends.low, share, 3, 6), 4302);
    CHECK_EQ(BandEnd(ends.high, share, 3, 6), 4414);
    // Without the talents the share is 3000 x 0.714 = 2142 and the band 2861 to 2963 before any percent.
    int32 const plain = PowerShare(3000, 0.714f, 0);
    CHECK_EQ(plain, 2142);
    CHECK_EQ(ends.low + plain, 2861);
    CHECK_EQ(ends.high + plain, 2963);
}

TEST(ShamanElementalKits_LavaBurstBandsAndTheCritRuleOfFuryAndLavaFlows)
{
    // Lava Burst 51505: base 1586, spread 383, so 1395 to 1777; the coefficient 0.628 gains Shamanism's 36: 3000 x 0.988 is 2964.
    ScaledEnds const ends = ScaledEndsOf(1.579f, 0.242f, kTable85);
    CHECK_EQ(ends.low, 1395);
    CHECK_EQ(ends.high, 1777);
    int32 const share = PowerShare(3000, 0.628f, 36);
    CHECK_EQ(share, 2964);
    // With Precision's 3 and Concussion's 6 and Call of Flame's 10 (the last two add in the damage operation: 16 percent, one sum): 5208 to 5664.
    CHECK_EQ(BandEnd(ends.low, share, 3, 16), 5208);
    CHECK_EQ(BandEnd(ends.high, share, 3, 16), 5664);
    // With none of those (the tier-3 stage): 4359 to 4741; a Lightning Bolt under the Elemental Mastery buff's 15 on the done damage: 4532 to 4649.
    CHECK_EQ(BandEnd(ends.low, share, 0, 0), 4359);
    CHECK_EQ(BandEnd(ends.high, share, 0, 0), 4741);
    ScaledEnds const bolt = ScaledEndsOf(0.767f, 0.133f, kTable85);
    int32 const boltShare = PowerShare(3000, 0.714f, 36);
    CHECK_EQ(BandEnd(bolt.low, boltShare, 15, 0), 4532);
    CHECK_EQ(BandEnd(bolt.high, boltShare, 15, 0), 4649);
    // The crit: a spell crit is half again (the bonus is half the damage); Elemental Fury adds 100 percent on that bonus (twice the
    // damage in all) and Lava Flows rank 3 24 percent more, the two summed before they multiply: 10000 + 5000 x 2.24 is 21200, not
    // 2.24 times the damage (22400). Fury alone is 20000.
    CHECK_EQ(CritTotal(10000, 0), 15000);
    CHECK_EQ(CritTotal(10000, 100), 20000);
    CHECK_EQ(CritTotal(10000, 124), 21200);
}

TEST(ShamanElementalKits_CostsCastTimesAndFlameShocksTickWithLavaFlows)
{
    // Convection rank 2 takes 10 percent off a cost of 6 percent of the base mana: of a base mana of 20000 the rule is 1200, then
    // 1080 (the percent first truncated, then the modifier).
    int32 const rule = 6 * 20000 / 100;
    CHECK_EQ(rule, 1200);
    CHECK_EQ(rule * 90 / 100, 1080);
    // Shamanism takes 500 ms off the casting times of Lightning Bolt (2500), Chain Lightning (2000) and Lava Burst (2000).
    CHECK_EQ(2500 - 500, 2000);
    CHECK_EQ(2000 - 500, 1500);
    // Elemental Mastery's haste of 20 divides the 2000 ms of a bolt by 1.20: 1666.67, which the engine's float truncates to 1666 and
    // the kit's judge (one millisecond either side of 1667) accepts.
    CHECK_EQ(int32(2000.0f * (100.0f / 120.0f)), 1666);
    // Flame Shock's tick: coefficient 0.142 of 1004.4879 is 142 with no spread; his 3000 spell power at 0.1 is 300; Lava Flows rank 3
    // adds 60 percent on the damage over time: (142 + 300) x 1.6 is 707 (Precision is absent on the tier-3 stage).
    ScaledEnds const tick = ScaledEndsOf(0.142f, 0.0f, kTable85);
    CHECK_EQ(tick.low, 142);
    CHECK_EQ(tick.high, 142);
    CHECK_EQ(PowerShare(3000, 0.1f, 0), 300);
    CHECK_EQ(BandEnd(tick.low, 300, 0, 60), 707);
}
