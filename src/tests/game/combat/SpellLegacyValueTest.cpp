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

/// The legacy value rule of UnitCombat::CalculateSpellDamage as the 4.3.4 client reads it (Spell_C_GetMinMaxPoints,
/// Spell_C.cpp:4266-4283, 4425-4447): one leaf for both paths, so a cast (the effect's base points, passed) and a read
/// without base points (the same base points, resolved by the host) are the same call. The numbers are 15595's, for
/// the spells named. The rounding of an aura's scaled amount (Combat::ScaledAuraPoints) is pinned at the end.


#include "support/TestHarness.h"
#include "combat/SpellBonus.h"

#include <limits>

namespace
{
    Combat::SpellLegacyValue Value(uint32 level, uint32 maxLevel, uint32 baseLevel, float perLevel,
                                   int32 basePoints, int32 dieSides, float perResource = 0.0f)
    {
        return Combat::SpellLegacyValueRange(level, maxLevel, baseLevel, perLevel, basePoints, dieSides, perResource);
    }

    bool Is(Combat::SpellLegacyValue const& v, int32 minPoints, int32 maxPoints)
    {
        return v.minPoints == minPoints && v.maxPoints == maxPoints;
    }
}

TEST(SpellLegacyValue_DieZeroIsTheBasePointsExactly)
{
    CHECK(Is(Value(85, 0, 0, 0.0f, 20, 0), 20, 20));    // Rallying Cry 97462 e0
    CHECK(Is(Value(85, 0, 0, 0.0f, 5, 0), 5, 5));       // the armor specializations 86092 e0
    CHECK(Is(Value(85, 0, 0, 0.0f, 0, 0), 0, 0));       // a passed 0 (Atonement)
}

TEST(SpellLegacyValue_DieOneIsExactlyOneAboveTheBase)
{
    CHECK(Is(Value(85, 0, 0, 0.0f, -1, 1), 0, 0));          // Shoot 20463 e0: the client's 0
    CHECK(Is(Value(85, 0, 0, 0.0f, 1999, 1), 2000, 2000));  // Combustion 75883 e1
}

TEST(SpellLegacyValue_ADieIsThrownFromOneAboveTheBaseToTheBasePlusTheDie)
{
    CHECK(Is(Value(85, 0, 0, 0.0f, 8, 3), 9, 11));              // Cannon Blast 42576 e0
    CHECK(Is(Value(85, 0, 0, 0.0f, 15486, 3), 15487, 15489));   // the same, with a passed value
    CHECK(Is(Value(85, 0, 0, 0.0f, 0, 5), 1, 5));               // Heavy Dynamite 3946
    CHECK(Is(Value(85, 0, 0, 0.0f, 719, 1441), 720, 2160));     // Lifeblood rank 8
    CHECK(Is(Value(85, 0, 0, 0.0f, 2, 3), 3, 5));               // Spark 32110
}

TEST(SpellLegacyValue_ANegativeDieIsOrderedForTheRoll)
{
    CHECK(Is(Value(85, 0, 0, 0.0f, 10, -3), 7, 11));
}

TEST(SpellLegacyValue_TheLevelPartIsAddedAndTheSumRoundedHalfUpOnce)
{
    CHECK(Is(Value(85, 80, 36, 0.432f, 46, 0), 65, 65));    // Whirlwind 1680 e1: 46 + 19.008
    CHECK(Is(Value(30, 80, 36, 0.432f, 46, 0), 46, 46));    // below its base level the part is 0
    CHECK(Is(Value(58, 0, 0, 0.828f, 77, 0), 125, 125));    // Overpower 7384 e0: 77 + 48.024
    CHECK(Is(Value(85, 0, 34, 1.13f, 97, 0), 155, 155));    // Hemorrhage 16511 e1: 154.63 rounds up
    CHECK(Is(Value(14, 0, 0, -0.2f, -2, 0), -5, -5));       // Curse of Thule 3237: -4.8
    CHECK(Is(Value(1, 0, 0, 0.5f, 0, 0), 1, 1));            // a half goes up
    CHECK(Is(Value(1, 0, 0, -0.5f, 0, 0), 0, 0));           // and a negative half goes up too
    CHECK(Is(Value(40, 0, 0, 1.0f, 9, 6), 50, 55));         // Strike 88161: [10 + L, 15 + L]
}

TEST(SpellLegacyValue_TheLevelBonusIsTheClients)
{
    Combat::SpellLegacyValue const pickLock = Value(85, 0, 0, 5.0f, 0, 0);
    CHECK_EQ(pickLock.level, 85u);                          // the spell's own level plays no part
    CHECK(Is(pickLock, 425, 425));                          // Pick Lock 1804
    CHECK_EQ(Value(85, 80, 36, 0.432f, 46, 0).level, 44u);  // min(level, maxLevel) - baseLevel
    CHECK_EQ(Value(85, 60, 0, 1.0f, 0, 0).level, 60u);      // maxLevel caps
    CHECK_EQ(Value(30, 0, 36, 1.0f, 0, 0).level, 0u);       // floored at 0
}

TEST(SpellLegacyValue_ComboPointsPassThrough)
{
    CHECK(Value(85, 0, 0, 0.0f, 10, 0, 1.5f).comboDamage == 1.5f);
    CHECK(Value(85, 0, 0, 0.0f, 10, 0).comboDamage == 0.0f);
}

TEST(SpellLegacyValue_TheSumIsSnappedToOneOver128BeforeTheRound)
{
    // Shrink 7289 e0: -1 and -0.3 a level, level bonus 45: the float sum is -14.50000095, the client's snap makes it -14.5
    CHECK(Is(Value(45, 0, 0, -0.3f, -1, 0), -14, -14));
    // Well Fed 65412 e1: 4 and 0.554 a level, level bonus 37: 24.498 snaps to 24.5 and rounds up
    CHECK(Is(Value(37, 0, 0, 0.554f, 4, 0), 25, 25));
}

TEST(SpellLegacyValue_LargeValuesStayExactAndNeverOverflow)
{
    int32 const most = std::numeric_limits<int32>::max();
    CHECK(Is(Value(85, 0, 0, 0.0f, 99999999, 0), 99999999, 99999999));          // Ice Barrier 69787 e0
    CHECK(Is(Value(85, 0, 0, 0.0f, 214748364, 0), 214748364, 214748364));       // the TEST totems 23789 and 61904
    CHECK(Is(Value(0, 0, 0, 1.0f, 214748365, 0), 214748365, 214748365));        // no level bonus: no float
    CHECK(Is(Value(85, 0, 0, 0.0f, most, 0), most, most));
    CHECK(Is(Value(85, 0, 0, 0.0f, most, 5), most, most));                      // base + die is clamped
    CHECK(Is(Value(85, 0, 0, 0.0f, std::numeric_limits<int32>::min(), -5),
             std::numeric_limits<int32>::min(), std::numeric_limits<int32>::min() + 1));
    CHECK(Is(Value(85, 0, 0, 1.0e10f, 0, 0), most, most));                      // a float beyond the range is clamped
    CHECK(Is(Value(85, 0, 0, -1.0e10f, 0, 0), std::numeric_limits<int32>::min(), std::numeric_limits<int32>::min()));
    CHECK(Is(Value(1, 0, 0, 0.4921875f, 65536, 0), 65536, 65536));              // from 2^16 no snap: no tie to even
    CHECK(Is(Value(1, 0, 0, 1.0f, 8388608, 0), 8388609, 8388609));              // from 2^23 no round: already whole
}

TEST(SpellLegacyValue_AnAuraScaledByLevelRoundsToTheNearestWholeNumber)
{
    CHECK_EQ(Combat::ScaledAuraPoints(4075.6f), 4076);      // Devotion Aura 465 e0 at 85: the sniff's 4076
    CHECK_EQ(Combat::ScaledAuraPoints(34.58f), 35);         // Retribution Aura 7294 e0 at 58: the sniff's 35
    CHECK_EQ(Combat::ScaledAuraPoints(584.76f), 585);       // Power Word: Fortitude 79105 e0 at 85
    CHECK_EQ(Combat::ScaledAuraPoints(531.6f), 532);        // Inner Fire 588 e1 at 85
    CHECK_EQ(Combat::ScaledAuraPoints(637.92f), 638);       // Fel Armor 28176 e0 at 85
    CHECK_EQ(Combat::ScaledAuraPoints(44.9918f), 45);       // Mage Armor 6117 e0 at 85
    CHECK_EQ(Combat::ScaledAuraPoints(584.49f), 584);       // a fraction below a half stays
    CHECK_EQ(Combat::ScaledAuraPoints(0.0f), 0);
}

TEST(SpellLegacyValue_AScaledAuraHalfGoesAwayFromZero)
{
    CHECK_EQ(Combat::ScaledAuraPoints(2.5f), 3);
    CHECK_EQ(Combat::ScaledAuraPoints(0.5f), 1);
    CHECK_EQ(Combat::ScaledAuraPoints(-2.5f), -3);          // a negative amount grows in size the same way
    CHECK_EQ(Combat::ScaledAuraPoints(-183.8061f), -184);   // Curse of the Elements 1490 e0 at 85
    CHECK_EQ(Combat::ScaledAuraPoints(-0.4f), 0);
}

TEST(SpellLegacyValue_AScaledAuraIsHeldToTheRangeOfAnInt)
{
    CHECK_EQ(Combat::ScaledAuraPoints(1.0e10f), std::numeric_limits<int32>::max());
    CHECK_EQ(Combat::ScaledAuraPoints(-1.0e10f), std::numeric_limits<int32>::min());
    CHECK_EQ(Combat::ScaledAuraPoints(std::numeric_limits<float>::quiet_NaN()), 0);
}

TEST(SpellLegacyValue_ACooldownTakesTheHasteOfAnAuraToItsPercent)
{
    // Sanctity of Battle (25956): aura 347, 100 percent. Crusader Strike's 4500 ms with no haste, with 25 percent
    // haste (a cast haste of 1 / 1.25) and with 50 percent.
    CHECK_EQ(Combat::HasteScaledCooldown(4500, 1.0f, 100), 4500);
    CHECK_EQ(Combat::HasteScaledCooldown(4500, 1.0f / 1.25f, 100), 3600);
    CHECK_EQ(Combat::HasteScaledCooldown(4500, 1.0f / 1.5f, 100), 3000);
    // Half the aura's percent takes half the haste: 4500 x (1 - 0.2 / 2) = 4050.
    CHECK_EQ(Combat::HasteScaledCooldown(4500, 1.0f / 1.25f, 50), 4050);
    CHECK_EQ(Combat::HasteScaledCooldown(4500, 1.0f / 1.25f, 0), 4500);
    // The nearest millisecond, as the client rounds it: 4498.65, 4499.55 and 4499.1.
    CHECK_EQ(Combat::HasteScaledCooldown(4500, 0.9997f, 100), 4499);
    CHECK_EQ(Combat::HasteScaledCooldown(4500, 0.9999f, 100), 4500);
    CHECK_EQ(Combat::HasteScaledCooldown(4500, 0.9998f, 100), 4499);
}

TEST(SpellLegacyValue_ACooldownKeepsItsValueForNothingToScale)
{
    // No cooldown, a negative one, a percent of 0 or less and a multiplier of 0 or less change nothing.
    CHECK_EQ(Combat::HasteScaledCooldown(0, 0.8f, 100), 0);
    CHECK_EQ(Combat::HasteScaledCooldown(-100, 0.8f, 100), -100);
    CHECK_EQ(Combat::HasteScaledCooldown(4500, 0.8f, -100), 4500);
    CHECK_EQ(Combat::HasteScaledCooldown(4500, 0.0f, 100), 4500);
    CHECK_EQ(Combat::HasteScaledCooldown(4500, -1.0f, 100), 4500);
    CHECK_EQ(Combat::HasteScaledCooldown(4500, std::numeric_limits<float>::quiet_NaN(), 100), 4500);
    // Only haste shortens it, as the client caps its multiplier at 1: a slow (1.25) and no haste leave it as it is, and
    // a percent past 100 never takes the cooldown below 0.
    CHECK_EQ(Combat::HasteScaledCooldown(4500, 1.25f, 100), 4500);
    CHECK_EQ(Combat::HasteScaledCooldown(4500, 1.0f, 100), 4500);
    CHECK_EQ(Combat::HasteScaledCooldown(4500, 0.5f, 300), 0);
    // Half of the largest cooldown is 1073741823.5: a tie goes to the even number.
    CHECK_EQ(Combat::HasteScaledCooldown(std::numeric_limits<int32>::max(), 0.5f, 100), 1073741824);
}
