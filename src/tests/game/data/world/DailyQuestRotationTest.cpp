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
#include "data/world/DailyQuestRotation.h"
#include "persistence/world/quests/QuestDataRepository.h"
#include "Utilities/Util.h"

#include <set>
#include <vector>

namespace
{
    QuestDailyRotationRow Row(uint32 quest, uint32 rotation, uint32 choice)
    {
        QuestDailyRotationRow row;
        row.quest = quest;
        row.rotation = rotation;
        row.choice = choice;
        return row;
    }

    // rotation 1: five quests; rotation 2: two choices, the second of two quests
    std::vector<QuestDailyRotationRow> Rows()
    {
        return { Row(11, 1, 1), Row(12, 1, 2), Row(13, 1, 3), Row(14, 1, 4), Row(15, 1, 5),
                 Row(21, 2, 1), Row(22, 2, 2), Row(23, 2, 2) };
    }

    time_t LocalTime(int day, int hour)
    {
        tm when = {};
        when.tm_year = 112;
        when.tm_mon = 7;
        when.tm_mday = day;
        when.tm_hour = hour;
        when.tm_isdst = -1;
        return mktime(&when);
    }
}

// One quest of a rotation is offered on each day, and over the days each has its turn.
TEST(DailyQuestRotation_OneADay)
{
    DailyQuestRotation rotation;
    rotation.Load(Rows());
    std::set<uint32> seen;
    for (uint32 day = 1; day <= 200; ++day)
    {
        rotation.SetDay(day);
        uint32 offered = 0;
        for (uint32 quest = 11; quest <= 15; ++quest)
        {
            if (rotation.IsOffered(quest))
            {
                ++offered;
                seen.insert(quest);
            }
        }
        CHECK_EQ(offered, 1u);
    }
    CHECK_EQ(seen.size(), 5u);
}

// Quests sharing a choice are offered together.
TEST(DailyQuestRotation_SharedChoice)
{
    DailyQuestRotation rotation;
    rotation.Load(Rows());
    for (uint32 day = 1; day <= 50; ++day)
    {
        rotation.SetDay(day);
        CHECK_EQ(rotation.IsOffered(22), rotation.IsOffered(23));
        CHECK(rotation.IsOffered(21) != rotation.IsOffered(22));
    }
}

// A quest in no rotation is always offered.
TEST(DailyQuestRotation_OtherQuests)
{
    DailyQuestRotation rotation;
    CHECK(rotation.IsOffered(11));
    rotation.Load(Rows());
    CHECK(rotation.IsOffered(99));
}

// The same rows on the same day give the same pick, as after a restart.
TEST(DailyQuestRotation_SameAfterReload)
{
    DailyQuestRotation before;
    DailyQuestRotation after;
    before.Load(Rows());
    after.Load(Rows());
    before.SetDay(77);
    after.SetDay(77);
    for (uint32 quest = 11; quest <= 23; ++quest)
    {
        CHECK_EQ(before.IsOffered(quest), after.IsOffered(quest));
    }
}

// A day's number changes at the reset, not at midnight, and a saved reset an hour off keeps it.
TEST(DailyQuestRotation_DayOfAReset)
{
    for (uint32 hour : { 0u, 6u, 23u })
    {
        uint32 const day = DailyQuestRotation::DayOf(LocalTime(10, int(hour)), hour);
        CHECK_EQ(DailyQuestRotation::DayOf(LocalTime(10, int(hour)) - HOUR, hour), day);
        CHECK_EQ(DailyQuestRotation::DayOf(LocalTime(10, int(hour)) + HOUR, hour), day);
        CHECK(DailyQuestRotation::DayOf(LocalTime(11, int(hour)), hour) != day);
    }
}
