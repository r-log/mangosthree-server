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

#ifndef MANGOS_H_DAILYQUESTROTATION
#define MANGOS_H_DAILYQUESTROTATION

#include "Platform/Define.h"
#include "Utilities/Singleton.h"

#include <ctime>
#include <map>
#include <set>
#include <vector>

struct QuestDailyRotationRow;

/**
 * The daily quests that take turns (`quest_daily_rotation`): of each rotation one choice is offered a day, the
 * same one to everybody, and it changes at the daily reset. A choice is a quest, or the quests sharing its number.
 *
 * The pick is worked out from the day's number and the rotation's, so it is nowhere saved and is the same after a
 * restart on the same day. A quest no rotation holds is always offered. Only starting a quest asks: one in the
 * log is handed in on any day.
 */
class DailyQuestRotation
{
    public:
        /// Reads `quest_daily_rotation`, leaving out the rows whose quest is unknown or not a daily.
        void LoadFromDB();

        /// Replaces the rotations with these rows. The day stays.
        void Load(std::vector<QuestDailyRotationRow> const& rows);

        /// The day whose quests are offered, set at startup and at every daily reset.
        void SetDay(uint32 day) { m_day = day; }
        uint32 Day() const { return m_day; }

        /// True when the quest may be started on the day set.
        bool IsOffered(uint32 quest) const;

        /// The number of the day that ends at the daily reset `reset`, the reset falling at `resetHour` local time.
        static uint32 DayOf(time_t reset, uint32 resetHour);

    private:
        struct Member
        {
            uint32 rotation = 0;
            uint32 choice = 0;
        };

        std::map<uint32, Member> m_members;                 ///< by quest
        std::map<uint32, std::set<uint32> > m_choices;      ///< by rotation
        uint32 m_day = 0;
};

#define sDailyQuestRotation MaNGOS::Singleton<DailyQuestRotation>::Instance()

#endif
