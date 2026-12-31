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

#ifndef MANGOS_H_QUESTCONTESTS
#define MANGOS_H_QUESTCONTESTS

#include "Platform/Define.h"
#include "persistence/world/events/GameEventDataRepository.h"
#include "Utilities/ObjectGuid.h"
#include "Utilities/Singleton.h"

#include <ctime>
#include <map>
#include <mutex>
#include <vector>

struct QuestContestRow;

/// What a game event's yell (`game_event_yell`) is said on.
enum GameEventYellMoment
{
    EVENT_YELL_START = 0,
    EVENT_YELL_END = 1,
    EVENT_YELL_CONTEST_WON = 2
};

/**
 * The quests of a game event that the world's first hand-in wins (`quest_contest`), and what game events yell
 * (`game_event_yell`).
 *
 * The first reward closes the quest to everyone until the event ends, and opens its consolation quest, if it has
 * one. The winner is kept in the characters database, so a restart within the event keeps the quest closed; a
 * winner from an earlier window of the event counts for nothing. Claim() is safe from two map threads at once.
 */
class QuestContests
{
    public:
        /// Reads the contests, the yells and the winners; must run after the game events.
        void LoadFromDB();

        /// Replaces the contests and yells with these rows. The winners stay.
        void Load(std::vector<QuestContestRow> const& contests, std::vector<GameEventYellRow> const& yells);

        /// False for a contest quest that has been won, and for a consolation quest while its contest is open.
        bool IsOffered(uint32 quest) const;

        /// Makes `winner` the winner of the contest quest and has the event yell it; false when another has won it.
        /// True for a quest that is no contest.
        bool Claim(uint32 quest, ObjectGuid winner);

        /// The event's start yell, unless it is resumed after a restart.
        void OnEventStart(uint16 event, bool resume);

        /// Forgets the winners of the event's quests and says the event's end yell.
        void OnEventStop(uint16 event);

        /// The start of the event window that holds `now`, of an event that started at `start` and occurs every
        /// `occurence` minutes.
        static time_t WindowStart(time_t start, uint32 occurence, time_t now);

        /// True when a player on `map` in `zone` hears the yell: its map, and one of its zones when it names any.
        static bool Hears(GameEventYellRow const& yell, uint32 map, uint32 zone);

    private:
        struct Win
        {
            uint32 guid = 0;
            time_t time = 0;
        };

        /// The game event that holds the quest (`game_event_quest`), 0 when none does.
        static uint16 EventOf(uint32 quest);

        bool IsWon(uint32 quest) const;                     ///< with the lock held
        void Yell(uint16 event, GameEventYellMoment moment, ObjectGuid winner) const;

        std::map<uint32, uint32> m_consolations;            ///< contest quest -> consolation quest, 0 when none
        std::vector<GameEventYellRow> m_yells;
        std::map<uint32, Win> m_wins;                       ///< by contest quest
        mutable std::mutex m_lock;                          ///< guards m_wins
};

#define sQuestContests MaNGOS::Singleton<QuestContests>::Instance()

#endif
