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

/// Combat::DamageWindow: the sum of the damage taken over a short span, the age of an entry read against the world's
/// millisecond clock.

#include "support/TestHarness.h"
#include "combat/DamageWindow.h"

TEST(DamageWindow_SumsTheEntriesNoOlderThanTheSpan)
{
    Combat::DamageWindow window(5000);
    CHECK_EQ(window.Sum(1000, 5000), uint32(0));
    window.Add(1000, 100);
    window.Add(3000, 250);
    CHECK_EQ(window.Sum(3000, 5000), uint32(350));
    // an entry exactly as old as the span counts
    CHECK_EQ(window.Sum(6000, 5000), uint32(350));
    CHECK_EQ(window.Sum(6001, 5000), uint32(250));
    CHECK_EQ(window.Sum(8001, 5000), uint32(0));
    // a shorter span reads less of the same record, and a read drops nothing
    CHECK_EQ(window.Sum(3000, 1000), uint32(250));
    CHECK_EQ(window.Sum(3000, 5000), uint32(350));
}

TEST(DamageWindow_ANewEntryDropsOnlyWhatIsTooOld)
{
    Combat::DamageWindow window(5000);
    window.Add(1000, 100);
    window.Add(6000, 1);
    CHECK_EQ(window.Sum(6000, 5000), uint32(101));
    window.Add(6001, 1);
    CHECK_EQ(window.Sum(6001, 100000), uint32(2));
}

TEST(DamageWindow_IsRightAcrossTheClocksWrap)
{
    Combat::DamageWindow window(5000);
    window.Add(0xFFFFF000u, 40);
    window.Add(0x00000100u, 2);
    CHECK_EQ(window.Sum(0x00000200u, 5000), uint32(42));
    CHECK_EQ(window.Sum(0x00001400u, 5000), uint32(2));
}

TEST(DamageWindow_HoldsASumAtTheLargestValue)
{
    Combat::DamageWindow window(5000);
    window.Add(10, 0xF0000000u);
    window.Add(20, 0xF0000000u);
    CHECK_EQ(window.Sum(30, 5000), uint32(0xFFFFFFFFu));
}
