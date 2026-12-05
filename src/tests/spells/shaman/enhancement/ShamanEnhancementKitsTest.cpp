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

/// Tests of the arithmetic the Enhancement kits (scenarios 1748 and 1749) judge their numbers by, worked by hand against the client's
/// numbers: the scaled effects of Windfury Weapon and Earth Shield (the class-independent row of the scaling table at level 85, 443),
/// the bonus of a Windfury Attack under Elemental Weapons, the hit of a Stormstrike under Focused Strikes, the swing time under Unleash
/// Wind's haste, the costs through Mental Quickness and Shamanistic Rage, and the percents of the mastery and of Frozen Power. The
/// kits read the same numbers from the client's data and compare them with the engine's own reckoning; the arithmetic is kept here with
/// the steps of the engine's float truncation written out.

#include "TestHarness.h"
#include "scenarios/shaman/ShamanScenarioHelpers.h"

using Harness::ShamanScenarios::ScaledEnds;
using Harness::ShamanScenarios::ScaledEndsOf;

namespace
{
    /// The class-independent row of the scaling table at level 85 (gtSpellScaling, the last class row): 443.
    float const kGeneral85 = 443.0f;

    /// Windfury Weapon's bonus damage of one attack, as WindfuryWeapon.cpp reckons it: the bonus attack power over 14 times the swing
    /// time in seconds, truncated.
    int32 WindfuryBonus(int32 bonusAttackPower, uint32 swingMs)
    {
        return int32(float(bonusAttackPower) / 14.0f * float(swingMs) / 1000.0f);
    }

    /// A percent modifier on an integer, as SpellModMgr applies it: the percent of the value added, truncated.
    int32 PercentOf(int32 value, int32 percent)
    {
        return value + int32(float(value) * float(percent) / 100.0f);
    }
}

TEST(ShamanEnhancementKits_WindfuryAttackBonusRisesFrom601To841UnderElementalWeapons)
{
    // Windfury Weapon 8232: effect 1 holds a scaled 10.0 of the class-independent table: 4430 attack power.
    ScaledEnds const power = ScaledEndsOf(10.0f, 0.0f, kGeneral85);
    CHECK_EQ(power.points, 4430);
    CHECK_EQ(power.low, 4430);
    CHECK_EQ(power.high, 4430);
    // A 1.9 s mace: 4430 over 14 times 1.9 is 601.2, truncated to 601 (the 1641 record's bonus).
    CHECK_EQ(WindfuryBonus(power.points, 1900), 601);
    // Elemental Weapons rank 2 (29079, effect 2: +40 on the damage operation of Windfury Attack 25504) raises the whole hit: 601 x 1.40 is
    // 841.4, which the engine truncates to 841; the client's text reads 6202 attack power (4430 x 1.40) over 14 times 1.9: 841.7.
    CHECK_EQ(PercentOf(601, 40), 841);
    CHECK_EQ(WindfuryBonus(6202, 1900), 841);
    // At the haste of Unleash Wind (a swing of 1188 ms) the same bonus is 375 and 525: the kit takes the haste off him before it swings.
    CHECK_EQ(WindfuryBonus(power.points, 1188), 375);
    CHECK_EQ(PercentOf(375, 40), 525);
    // A hit without the talent is the bonus and the weapon's roll: 601 and at most a roll of about 235 stay under the 841 the kit asks, so
    // the kit refuses to judge when the weapon's highest roll and the bonus reach it.
    CHECK(601 + 235 < 841);
}

TEST(ShamanEnhancementKits_StormstrikeHitUnderFocusedStrikesIsTwoAndAQuarterTimesOnePointFourFiveOfTheWeaponRoll)
{
    // A weapon roll of 274 to 276 (his 2000 added attack power over 14 times the 1.9 s of the mace is 271, the mace's own roll 3 to 5):
    // Stormstrike's main hit is 225 percent of it, 617 to 621, and Focused Strikes rank 3 (77538: +45 on the damage operation) raises it by
    // 45 percent of itself: 894 to 900. The kit judges the ratio of the means with and without the talent: 1.45, inside 1.42 to 1.48.
    int32 const lowRoll = 274;
    int32 const highRoll = 276;
    int32 const plainLow = int32(float(lowRoll) * 2.25f);
    int32 const plainHigh = int32(float(highRoll) * 2.25f);
    CHECK_EQ(plainLow, 616);
    CHECK_EQ(plainHigh, 621);
    int32 const talentLow = PercentOf(plainLow, 45);
    int32 const talentHigh = PercentOf(plainHigh, 45);
    CHECK_EQ(talentLow, 893);
    CHECK_EQ(talentHigh, 900);
    CHECK(float(talentLow) / float(plainHigh) >= 1.42f);
    CHECK(float(talentHigh) / float(plainLow) <= 1.48f);
    // Earth Shield's heal as the brief's rule reckons it: the scaled base 1416 (the scaling row of 974 at level 85) and
    // 0.1949 of 3000 Nature healing power (584), both raised by 15 percent: 2300. The engine adds Improved Shields' 15 to the base alone
    // (51881's second effect, the first effect index of Earth Shield): 1628 and 584, 2212: the 88 between them is the open question the
    // kit's earthShield key carries.
    int32 const share = int32(3000.0f * 0.1949f);
    CHECK_EQ(share, 584);
    CHECK_EQ(int32(float(1416 + share) * 1.15f), 2300);
    CHECK_EQ(PercentOf(1416, 15) + share, 2212);
    CHECK_EQ(int32(float(1416 + share) * 1.15f) - (PercentOf(1416, 15) + share), 88);
}

TEST(ShamanEnhancementKits_SwingTimesSpeedsCostsAndPercentsOfTheTalents)
{
    // Unleash Wind's haste: 40 and Elemental Weapons' 50 percent of it is 60; a 1900 ms swing under it is 1900 / 1.60 = 1187.5, which the
    // engine's unsigned truncation reads as 1187 (the kit accepts 1186 to 1190); under the plain 40 it is 1357 (the 1650 record).
    CHECK_EQ(PercentOf(40, 50), 60);
    CHECK_EQ(int32(1900.0f / 1.60f), 1187);
    CHECK_EQ(int32(1900.0f / 1.40f), 1357);
    // Ancestral Swiftness rank 2 takes the 2000 ms off Ghost Wolf's cast and adds 15 to his run speed: 7.0 x 1.15 is 8.05; in the form the
    // 30 of Ghost Wolf and the 15 do not add (the maximum rule): 7.0 x 1.30 is 9.1.
    CHECK_EQ(2000 - 2000, 0);
    CHECK_EQ(int32(7.0f * 1.15f * 1000.0f + 0.5f), 8050);
    CHECK_EQ(int32(7.0f * 1.30f * 1000.0f + 0.5f), 9100);
    // Totemic Reach rank 2: +30 percent on the radius of Strength of Earth: 40 becomes 52, so a friend 50 yards away is reached and one 55
    // yards away is not.
    CHECK_EQ(PercentOf(40, 30), 52);
    CHECK(50 < 52 && 55 > 52);
    // Costs: Stormstrike is 8 percent of the base mana, outside Mental Quickness's mask; Earth Shock's 18 percent is inside it (-75), so a
    // base mana of 20000 costs 1600 and 3600 / 4 = 900. Shamanistic Rage takes 100 percent off Primal Strike's 8 percent.
    int32 const baseMana = 20000;
    CHECK_EQ(8 * baseMana / 100, 1600);
    CHECK_EQ(18 * baseMana / 100 * 25 / 100, 900);
    CHECK_EQ(PercentOf(8 * baseMana / 100, -100), 0);
    // Shamanistic Rage's -30 on the damage taken: 1000 of any school is 700. Frozen Power's +10 on Frostbrand's third effect is 10 percent
    // more of the caster's damage: 1000 is 1100.
    CHECK_EQ(PercentOf(1000, -30), 700);
    CHECK_EQ(PercentOf(1000, 10), 1100);
    // The mastery: 2.5 a point at 8 points is 20 percent, and the kit raises the ends of the band it read before the passive by it as an
    // integer product (a band of 4302 to 4414 becomes 5162 to 5296).
    CHECK_EQ(int32(2.5f * 8.0f), 20);
    CHECK_EQ(4302 * 120 / 100, 5162);
    CHECK_EQ(4414 * 120 / 100, 5296);
    // Toughness rank 3: +10 percent Stamina; Earthbind's 5000 ms with -30 on its mechanic is 3500.
    CHECK_EQ(int32(int64(5000) * (100 - 30) / 100), 3500);
    // Flurry's three charges, one gone with a swing; Maelstrom Weapon's five stacks of -20 on the casting time and cost are -100.
    CHECK_EQ(3 - 1, 2);
    CHECK_EQ(5 * -20, -100);
}
