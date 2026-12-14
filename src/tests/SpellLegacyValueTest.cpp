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

/// The legacy value rule of Unit::CalculateSpellDamage as the 4.3.4 client reads it (Spell_C_GetMinMaxPoints,
/// Spell_C.cpp:4266-4283, 4425-4447): one leaf for both paths, so a cast (the effect's base points, passed) and a read
/// without base points (the same base points, resolved by the host) are the same call. The numbers are 15595's, for
/// the spells named.


#include "TestHarness.h"
#include "combat/SpellBonus.h"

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
