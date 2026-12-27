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

/// Tests of spells/classes/ClassScripts.cpp: the gate of a talent that works once in a while.

#include "support/TestHarness.h"
#include "spells/classes/ClassScripts.h"

TEST(ClassScripts_OpensGate_OpensAgainAfterTheGapAndAcrossTheClocksWrap)
{
    int32 word = 0;
    CHECK(ClassScripts::OpensGate(word, 1000, 2000));
    CHECK(!ClassScripts::OpensGate(word, 2999, 2000));
    CHECK(ClassScripts::OpensGate(word, 3000, 2000));

    word = 0;
    CHECK(ClassScripts::OpensGate(word, 0xFFFFFF00u, 2000));
    CHECK(!ClassScripts::OpensGate(word, 0x00000100u, 2000));
    CHECK(ClassScripts::OpensGate(word, 0x000006D1u, 2000));

    word = 0;
    CHECK(ClassScripts::OpensGate(word, 0, 2000));
    CHECK_EQ(word, 1);                                                      // 0 would read as never
}
