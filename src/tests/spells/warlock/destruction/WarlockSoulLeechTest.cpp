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

/// Tests of the leaves of the warlock's soul leech (destruction/SoulLeech.cpp).

#include "support/TestHarness.h"
#include "spells/classes/warlock/destruction/SoulLeech.h"

TEST(WarlockDestructionProcs_SoulLeechsHealRestoresThePercentOfBothTheHealthAndTheMana)
{
    // Rank 1 (2 percent) and rank 2 (4): the value for the heal's first effect (health) and its second (mana); the third
    // effect it has not keeps no value.
    Warlock::SoulLeechBasePoints const first = Warlock::SoulLeechPoints(2);
    CHECK_EQ(first.points[EFFECT_INDEX_0], int32(2));
    CHECK_EQ(first.points[EFFECT_INDEX_1], int32(2));
    CHECK_EQ(first.points[EFFECT_INDEX_2], int32(0));

    Warlock::SoulLeechBasePoints const second = Warlock::SoulLeechPoints(4);
    CHECK_EQ(second.points[EFFECT_INDEX_0], int32(4));
    CHECK_EQ(second.points[EFFECT_INDEX_1], int32(4));
    CHECK_EQ(second.points[EFFECT_INDEX_2], int32(0));
}
