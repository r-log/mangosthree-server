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

#include "support/TestHarness.h"
#include "data/world/QuestContests.h"
#include "persistence/world/events/GameEventDataRepository.h"
#include "Common/TimeConstants.h"

// The window of a weekly event that holds a time: a winner from an earlier one counts for nothing.
TEST(QuestContests_WindowStart)
{
    time_t const start = 1000000;
    time_t const week = 10080 * MINUTE;
    CHECK(QuestContests::WindowStart(start, 10080, start) == start);
    CHECK(QuestContests::WindowStart(start, 10080, start + week - 1) == start);
    CHECK(QuestContests::WindowStart(start, 10080, start + week) == start + week);
    CHECK(QuestContests::WindowStart(start, 10080, start + 3 * week + 7200) == start + 3 * week);
    CHECK(QuestContests::WindowStart(start, 10080, start - 1) == start);
}

// A yell is heard on its map, in one of its two zones when it names any.
TEST(QuestContests_Hears)
{
    GameEventYellRow yell;
    yell.map = 571;
    CHECK(QuestContests::Hears(yell, 571, 4395));
    CHECK(!QuestContests::Hears(yell, 0, 4395));

    yell.map = 0;
    yell.zone = 33;
    yell.otherZone = 5287;
    CHECK(QuestContests::Hears(yell, 0, 33));
    CHECK(QuestContests::Hears(yell, 0, 5287));
    CHECK(!QuestContests::Hears(yell, 0, 12));
}
