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

/// Tests of the numbers scenarios 1915 and 1916 read, over plain numbers (the scenarios run the engine's own calls):
/// the amount of Unshackled Fury's two spell modifiers (76856, coefficient 5.6 on both effects) at the mastery a Fury
/// warrior holds at no rating, 2.00 (the Mastery passive's 8 less Precision's 6), and at ten points more, and the rage
/// a white swing of the main hand and of the off hand pays with the one-hander of 2.6 s the dual-wield scenario holds.

#include <cmath>

#include "support/TestHarness.h"
#include "entities/unit/Unit.h"
#include "combat/Rage.h"
#include "combat/SpellBonus.h"

namespace
{
    bool Near(float a, float b, float tolerance)
    {
        return std::fabs(a - b) <= tolerance;
    }

    /// The coefficient of 76856's effects 0 and 1 (EffectBonusCoefficient 5.6, in the 4.3.4 client data).
    float const UNSHACKLED_FURY_COEFFICIENT = 5.6f;

    /// The mastery rating per mastery point at level 85 (gtCombatRatings' value for the mastery, class scalar 1.0).
    float const MASTERY_RATING_PER_POINT = 179.28f;
}

TEST(WarriorUnshackledFury_TheMasteryAmountIsFivePointSixAPoint)
{
    // at no rating: 8 less 6 is 2 points, 11.2 percent
    CHECK(Near(Combat::MasteryAmount(UNSHACKLED_FURY_COEFFICIENT, 2.0f), 11.2f, 1e-4f));
    // with ten points more: 12 points, 67.2 percent
    CHECK(Near(Combat::MasteryAmount(UNSHACKLED_FURY_COEFFICIENT, 12.0f), 67.2f, 1e-4f));
    // no mastery, no amount
    CHECK(Near(Combat::MasteryAmount(UNSHACKLED_FURY_COEFFICIENT, 0.0f), 0.0f, 1e-6f));
}

TEST(WarriorUnshackledFury_TheAuraShowsTheIntegerOfTheAmount)
{
    // the aura's own amount is the integer of the spell modifier's value (Aura::SetModifierValue), while the modifier
    // keeps the fraction: the removed multiplier by his rage read 11 of the 11.2 and 67 of the 67.2
    CHECK(int32(Combat::MasteryAmount(UNSHACKLED_FURY_COEFFICIENT, 2.0f)) == 11);
    CHECK(int32(Combat::MasteryAmount(UNSHACKLED_FURY_COEFFICIENT, 12.0f)) == 67);
}

TEST(WarriorUnshackledFury_TenPointsOfMasteryAreAbout1793Rating)
{
    // the rating scenario 1915 puts on him: 1793 rating is 10.0011 points at 179.28 a point, so his mastery is 12.00 to
    // the hundredth and the modifier 67.2 to a part in a thousand
    float const points = 2.0f + 1793.0f / MASTERY_RATING_PER_POINT;
    CHECK(Near(points, 12.0f, 0.005f));
    CHECK(Near(Combat::MasteryAmount(UNSHACKLED_FURY_COEFFICIENT, points), 67.2f, 0.07f));
}

TEST(WarriorUnshackledFury_ASwingOfEachHandPaysItsRage)
{
    // 6.5 rage a second of the main hand's base attack time, in tenths: the one-hander of 2600 ms pays 169, the off
    // hand half
    CHECK(Combat::WhiteSwingRage(2600, false, 0, 1.0f) == 169);
    CHECK(Combat::WhiteSwingRage(2600, true, 0, 1.0f) == 84);
}
