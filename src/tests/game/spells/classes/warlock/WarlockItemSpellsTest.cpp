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

/// Tests of the leaves of the warlock's item spells (ItemSpells.cpp).

#include "support/TestHarness.h"
#include "spells/classes/warlock/ItemSpells.h"

TEST(WarlockHavocWards_CheatDeathActsOnTheHitThatTakesTheHolderFromAtOrAboveAFifthOfHisHealthToBelowIt)
{
    // A fifth of 5000 is 1000: 1000 less 1 is below it, 999 is under it before the hit, and a hit of nothing leaves it.
    CHECK(Warlock::CheatDeathTakes(1000, 5000, 100));
    CHECK(Warlock::CheatDeathTakes(1000, 5000, 1));
    CHECK(!Warlock::CheatDeathTakes(999, 5000, 1));
    CHECK(!Warlock::CheatDeathTakes(1000, 5000, 0));
    CHECK(!Warlock::CheatDeathTakes(0, 5000, 100));

    // From above it: the hit has to take him under it, and a blow that kills him does too.
    CHECK(Warlock::CheatDeathTakes(5000, 5000, 4001));
    CHECK(!Warlock::CheatDeathTakes(5000, 5000, 4000));
    CHECK(Warlock::CheatDeathTakes(5000, 5000, 5000));
    CHECK(Warlock::CheatDeathTakes(1200, 5000, 4000));
    CHECK(!Warlock::CheatDeathTakes(5000, 5000, 100));

    // A fifth is cut as the engine's integer division cuts it: 5004 over 5 is 1000.
    CHECK(Warlock::CheatDeathTakes(1000, 5004, 1));
    CHECK(!Warlock::CheatDeathTakes(999, 5004, 1));

    // No maximum: a fifth of 0; the arm's signed sum lets a hit take 0 health below it, and refuses one that leaves 0.
    CHECK(Warlock::CheatDeathTakes(0, 0, 1));
    CHECK(!Warlock::CheatDeathTakes(1, 0, 1));

    // The arm's own expression, `health - damage >= a fifth || health < a fifth` refusing, over a grid of values.
    uint32 const maxima[] = { 5000, 5003, 100000 };
    uint32 const healths[] = { 0, 999, 1000, 1001, 2500, 4999, 5000, 20000, 100000 };
    uint32 const damages[] = { 0, 1, 100, 999, 1000, 4000, 5000, 6000, 80000 };
    for (uint32 maxHealth : maxima)
    {
        for (uint32 health : healths)
        {
            if (health > maxHealth)
            {
                continue;
            }
            for (uint32 damage : damages)
            {
                int32 const fifth = int32(maxHealth) / 5;
                bool const armRefuses = int32(health) - int32(damage) >= fifth || int32(health) < fifth;
                CHECK_EQ(Warlock::CheatDeathTakes(health, maxHealth, damage), !armRefuses);
            }
        }
    }
}
