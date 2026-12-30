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

#include "DailyQuestRotation.h"
#include "Log/Log.h"
#include "ObjectMgr.h"
#include "QuestDef.h"
#include "Utilities/Util.h"
#include "persistence/world/quests/QuestDataRepository.h"

#include <iterator>
#include <map>
#include <set>
#include <vector>

namespace
{
    // SplitMix64's finaliser: neighbouring days and rotations give unrelated picks, the same on every build
    uint64 Mix(uint64 value)
    {
        value += 0x9E3779B97F4A7C15ULL;
        value = (value ^ (value >> 30)) * 0xBF58476D1CE4E5B9ULL;
        value = (value ^ (value >> 27)) * 0x94D049BB133111EBULL;
        return value ^ (value >> 31);
    }
}

void DailyQuestRotation::LoadFromDB()
{
    std::vector<QuestDailyRotationRow> rows;
    for (QuestDailyRotationRow const& row : QuestDataRepository::QueryDailyRotations())
    {
        Quest const* quest = sObjectMgr.GetQuestTemplate(row.quest);
        if (!quest || !quest->IsDaily())
        {
            sLog.outErrorDb("Table `quest_daily_rotation` has quest %u, which is not a daily quest.", row.quest);
            continue;
        }
        rows.push_back(row);
    }
    Load(rows);
    sLog.outString(">> Loaded %u daily quests in %u rotations", uint32(m_members.size()), uint32(m_choices.size()));
    sLog.outString();
}

void DailyQuestRotation::Load(std::vector<QuestDailyRotationRow> const& rows)
{
    m_members.clear();
    m_choices.clear();
    for (QuestDailyRotationRow const& row : rows)
    {
        Member& member = m_members[row.quest];
        member.rotation = row.rotation;
        member.choice = row.choice;
        m_choices[row.rotation].insert(row.choice);
    }
}

bool DailyQuestRotation::IsOffered(uint32 quest) const
{
    std::map<uint32, Member>::const_iterator const member = m_members.find(quest);
    if (member == m_members.end())
    {
        return true;
    }

    std::set<uint32> const& choices = m_choices.find(member->second.rotation)->second;
    uint64 const seed = (uint64(m_day) << 32) | member->second.rotation;
    return *std::next(choices.begin(), Mix(seed) % choices.size()) == member->second.choice;
}

uint32 DailyQuestRotation::DayOf(time_t reset, uint32 resetHour)
{
    // the date of the noon beside the reset: an hour's shift of a saved reset (daylight saving) keeps the date
    tm const noon = safe_localtime(reset - time_t(resetHour) * HOUR + 12 * HOUR);
    return uint32(noon.tm_year) * 366 + uint32(noon.tm_yday);
}
