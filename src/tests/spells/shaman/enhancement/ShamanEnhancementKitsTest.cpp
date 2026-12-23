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

#include "support/TestHarness.h"
#include "Harness/scenarios/shaman/ShamanScenarioHelpers.h"
#include "spells/classes/shaman/enhancement/WindfuryWeapon.h"
#include "spells/classes/shaman/restoration/EarthShield.h"
#include "data/world/ObjectMgr.h"

using Harness::ShamanScenarios::ScaledEnds;
using Harness::ShamanScenarios::ScaledEndsOf;

namespace
{
    /// The class-independent row of the scaling table at level 85 (gtSpellScaling, the last class row): 443.
    float const kGeneral85 = 443.0f;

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
    // A 1.9 s mace: the engine's own reckoning of the bonus is 4430 over 14 times 1.9, 601.2 truncated to 601 (the 1641 record's bonus).
    CHECK_EQ(Shaman::WindfuryBonusDamage(power.points, 1900), 601);
    // Elemental Weapons rank 2 (29079, effect 2: +40 on the damage operation of Windfury Attack 25504) raises the whole hit: 601 x 1.40
    // is 841.4, which the engine truncates to 841; the client's text reads 6202 attack power (4430 x 1.40) over 14 times 1.9: 841.7.
    CHECK_EQ(PercentOf(601, 40), 841);
    CHECK_EQ(Shaman::WindfuryBonusDamage(6202, 1900), 841);
    // The proc reads the unhasted swing time (Unit::GetAttackTime divides the haste back out), so Unleash Wind's haste leaves the bonus
    // at 601; at a hasted 1188 ms it would be 375, which the kit's guard on the weapon's roll would not mistake for the wanted hit.
    CHECK_EQ(Shaman::WindfuryBonusDamage(power.points, 1188), 375);
    // A hit without the talent is the bonus and the weapon's roll: 601 and at most a roll of about 235 stay under the 841 the kit asks, so
    // the kit refuses to judge when the weapon's highest roll and the bonus reach it.
    CHECK(601 + 235 < 841);
}

TEST(ShamanEnhancementKits_StormstrikeHitUnderFocusedStrikesAndEarthShieldUnderImprovedShields)
{
    // A weapon roll of 274 to 276 (his 2000 added attack power over 14 times the 1.9 s of the mace is 271, the mace's own roll 3 to 5):
    // Stormstrike's main hit is 225 percent of it, 616 to 621, and Focused Strikes rank 3 (77538: +45 on the damage operation) raises it
    // by 45 percent of itself: 893 to 900. The kit judges the ratio of the means with and without the talent, the blocked part of each
    // hit added back: 1.45, inside 1.42 to 1.48.
    int32 const plainLow = int32(274.0f * 2.25f);
    int32 const plainHigh = int32(276.0f * 2.25f);
    CHECK_EQ(plainLow, 616);
    CHECK_EQ(plainHigh, 621);
    int32 const talentLow = PercentOf(plainLow, 45);
    int32 const talentHigh = PercentOf(plainHigh, 45);
    CHECK_EQ(talentLow, 893);
    CHECK_EQ(talentHigh, 900);
    CHECK(float(talentLow) / float(plainHigh) >= 1.42f);
    CHECK(float(talentHigh) / float(plainLow) <= 1.48f);
    // A creature's block takes 30 percent off a melee-class hit and the log carries it: 900 is logged as 630 with 270 blocked, and the sum
    // is the hit again.
    CHECK_EQ(900 - int32(900.0f * 30 / 100), 630);
    CHECK_EQ(630 + int32(900.0f * 30 / 100), 900);
    // Earth Shield's heal, as the engine fixes it at the cast: Improved Shields rank 3 (51881, second effect: operation 3, the points of
    // 974's effect 0) raises the scaled base 1416 by 15 percent to 1628, and the 0.1949 share of 3000 Nature healing power (584) is added
    // to it, not raised: 2212. The same talent's first effect (operation 0) multiplies the whole damage of Lightning Shield's orb.
    int32 const share = Shaman::EarthShieldShare(3000, Shaman::EarthShieldCoefficient());
    CHECK_EQ(share, 584);
    CHECK_EQ(PercentOf(1416, 15), 1628);
    CHECK_EQ(PercentOf(1416, 15) + share, 2212);
}

TEST(ShamanEnhancementKits_SwingTimesSpeedsCostsAndPercentsOfTheTalents)
{
    // Unleash Wind's haste: 40 and Elemental Weapons' 50 percent of it is 60; the hasted swing lives in the base attack time field alone:
    // 1900 x (100 / 160) is 1187.5, which the kit's rounding reads as 1188 (1650 reads the field too: 1357 at the plain 40).
    CHECK_EQ(PercentOf(40, 50), 60);
    CHECK_EQ(int32(1900.0f * 100.0f / 160.0f + 0.5f), 1188);
    CHECK_EQ(int32(1900.0f * 100.0f / 140.0f + 0.5f), 1357);
    // Ancestral Swiftness rank 2 adds 15 to his run speed: 7.0 x 1.15 is 8.05; in the form the 30 of Ghost Wolf and the 15 do not add
    // (the maximum rule): 7.0 x 1.30 is 9.1.
    CHECK_EQ(int32(7.0f * 1.15f * 1000.0f + 0.5f), 8050);
    CHECK_EQ(int32(7.0f * 1.30f * 1000.0f + 0.5f), 9100);
    // Totemic Reach rank 2: +30 percent on the radius of Strength of Earth: 40 becomes 52. The totem stands about 3.4 yards from him on
    // the side away from the friends, so a friend 46 yards from him is 42.7 to 49.4 yards from it (inside 52, beyond the untalented 40)
    // and one 58 yards from him at least 54.6 (beyond 52).
    CHECK_EQ(PercentOf(40, 30), 52);
    CHECK(46.0f - 3.35f > 40.0f && 46.0f + 3.35f < 52.0f && 58.0f - 3.35f > 52.0f);
    // Costs: Stormstrike is 8 percent of the base mana, outside Mental Quickness's mask; Earth Shock's 18 percent is inside it (-75), so
    // a base mana of 20000 costs 1600 and 3600 / 4 = 900. Shamanistic Rage takes 100 percent off Primal Strike's 8 percent.
    int32 const baseMana = 20000;
    CHECK_EQ(8 * baseMana / 100, 1600);
    CHECK_EQ(18 * baseMana / 100 * 25 / 100, 900);
    CHECK_EQ(PercentOf(8 * baseMana / 100, -100), 0);
    // Shamanistic Rage's -30 on the damage taken: 1000 of any school is 700. Frozen Power's +10 on Frostbrand's third effect is 10
    // percent more of the caster's damage: 1000 is 1100.
    CHECK_EQ(PercentOf(1000, -30), 700);
    CHECK_EQ(PercentOf(1000, 10), 1100);
    // The mastery: 2.5 a point at 8 points is 20 percent, and the kit raises the ends of the band it read before the passive by it as an
    // integer product (a band of 4302 to 4414 becomes 5162 to 5296); a spell crit adds half.
    CHECK_EQ(int32(2.5f * 8.0f), 20);
    CHECK_EQ(4302 * 120 / 100, 5162);
    CHECK_EQ(4414 * 120 / 100, 5296);
    CHECK_EQ(5162 + 5162 / 2, 7743);
    // Toughness rank 3: Earthbind's 5000 ms with -30 on its mechanic is 3500.
    CHECK_EQ(int32(int64(5000) * (100 - 30) / 100), 3500);
}
