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

#include "QuestContests.h"
#include "GameEventMgr.h"
#include "ObjectMgr.h"
#include "QuestDef.h"
#include "data/hooks/WorldBroadcast.h"
#include "Common/TimeConstants.h"
#include "Log/Log.h"
#include "persistence/characters/quests/QuestContestRepository.h"
#include "persistence/world/events/GameEventDataRepository.h"
#include "persistence/world/quests/QuestDataRepository.h"

#include <algorithm>
#include <map>
#include <mutex>
#include <utility>
#include <vector>

void QuestContests::LoadFromDB()
{
    std::vector<QuestContestRow> contests;
    for (QuestContestRow const& row : QuestDataRepository::QueryContests())
    {
        if (!sObjectMgr.GetQuestTemplate(row.quest) || !EventOf(row.quest) ||
            (row.consolation && !sObjectMgr.GetQuestTemplate(row.consolation)))
        {
            sLog.outErrorDb("Table `quest_contest` has quest %u, which is no quest of a game event, or an unknown consolation.", row.quest);
            continue;
        }
        contests.push_back(row);
    }

    std::vector<GameEventYellRow> yells;
    for (GameEventYellRow const& row : GameEventDataRepository::QueryEventYells())
    {
        if (!sGameEventMgr.IsValidEvent(row.event) || row.moment > EVENT_YELL_CONTEST_WON ||
            !ObjectMgr::GetCreatureTemplate(row.speaker) || !sObjectMgr.GetMangosStringLocale(row.text))
        {
            sLog.outErrorDb("Table `game_event_yell` has a row of event %u with an unknown event, moment, speaker or text.", row.event);
            continue;
        }
        yells.push_back(row);
    }
    Load(contests, yells);

    std::lock_guard<std::mutex> guard(m_lock);
    m_wins.clear();
    for (QuestContestWinnerRow const& row : QuestContestRepository::QueryWinners())
    {
        Win& win = m_wins[row.quest];
        win.guid = row.guid;
        win.time = time_t(row.time);
    }
    sLog.outString(">> Loaded %u quest contests and %u game event yells", uint32(m_consolations.size()), uint32(m_yells.size()));
    sLog.outString();
}

void QuestContests::Load(std::vector<QuestContestRow> const& contests, std::vector<GameEventYellRow> const& yells)
{
    m_consolations.clear();
    for (QuestContestRow const& row : contests)
    {
        m_consolations[row.quest] = row.consolation;
    }
    m_yells = yells;
}

uint16 QuestContests::EventOf(uint32 quest)
{
    GameEventMgr::GameEventQuestMap const& events = sGameEventMgr.GetEventQuests();
    for (size_t event = 0; event < events.size(); ++event)
    {
        if (std::find(events[event].begin(), events[event].end(), quest) != events[event].end())
        {
            return uint16(event);
        }
    }
    return 0;
}

time_t QuestContests::WindowStart(time_t start, uint32 occurence, time_t now)
{
    if (!occurence || now <= start)
    {
        return start;
    }
    return now - (now - start) % (time_t(occurence) * MINUTE);
}

bool QuestContests::IsWon(uint32 quest) const
{
    std::map<uint32, Win>::const_iterator const win = m_wins.find(quest);
    if (win == m_wins.end())
    {
        return false;
    }

    uint16 const event = EventOf(quest);
    if (!event || event >= sGameEventMgr.GetEventMap().size())
    {
        return false;
    }
    GameEventData const& data = sGameEventMgr.GetEventMap()[event];
    return win->second.time >= WindowStart(data.start, data.occurence, time(NULL));
}

bool QuestContests::IsOffered(uint32 quest) const
{
    std::map<uint32, uint32>::const_iterator const contest = m_consolations.find(quest);
    if (contest != m_consolations.end())
    {
        std::lock_guard<std::mutex> guard(m_lock);
        return !IsWon(quest);
    }

    for (std::pair<uint32 const, uint32> const& other : m_consolations)
    {
        if (other.second == quest)
        {
            std::lock_guard<std::mutex> guard(m_lock);
            return IsWon(other.first);
        }
    }
    return true;
}

bool QuestContests::Claim(uint32 quest, ObjectGuid winner)
{
    if (m_consolations.find(quest) == m_consolations.end())
    {
        return true;
    }

    {
        std::lock_guard<std::mutex> guard(m_lock);
        if (IsWon(quest))
        {
            return false;
        }
        Win& win = m_wins[quest];
        win.guid = winner.GetCounter();
        win.time = time(NULL);
        QuestContestRepository::SaveWinner(quest, win.guid, uint64(win.time));
    }

    Yell(EventOf(quest), EVENT_YELL_CONTEST_WON, winner);
    return true;
}

void QuestContests::OnEventStart(uint16 event, bool resume)
{
    if (!resume)
    {
        Yell(event, EVENT_YELL_START, ObjectGuid());
    }
}

void QuestContests::OnEventStop(uint16 event)
{
    {
        std::lock_guard<std::mutex> guard(m_lock);
        for (std::map<uint32, Win>::iterator itr = m_wins.begin(); itr != m_wins.end();)
        {
            if (EventOf(itr->first) == event)
            {
                QuestContestRepository::DeleteWinner(itr->first);
                itr = m_wins.erase(itr);
            }
            else
            {
                ++itr;
            }
        }
    }
    Yell(event, EVENT_YELL_END, ObjectGuid());
}

bool QuestContests::Hears(GameEventYellRow const& yell, uint32 map, uint32 zone)
{
    return map == yell.map && (!yell.zone || zone == yell.zone || zone == yell.otherZone);
}

void QuestContests::Yell(uint16 event, GameEventYellMoment moment, ObjectGuid winner) const
{
    for (GameEventYellRow const& yell : m_yells)
    {
        MangosStringLocale const* text = yell.event == event && yell.moment == moment
                                         ? sObjectMgr.GetMangosStringLocale(yell.text) : NULL;
        if (text)
        {
            sWorldBroadcast.EventYelled(yell, *text, winner);
        }
    }
}
