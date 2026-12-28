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

#include "AchievementRepository.h"
#include "Database/DatabaseEnv.h"
#include "persistence/RowReader.h"

#include <string>

namespace AchievementRepository
{
    static CompletedAchievementRow ReadCompletedAchievement(Field* fields)
    {
        CompletedAchievementRow row;
        row.achievement = fields[0].GetUInt32();
        return row;
    }

    std::vector<CompletedAchievementRow> QueryCompletedAchievements()
    {
        QueryResult* result = CharacterDatabase.Query("SELECT `achievement` FROM `character_achievement` GROUP BY `achievement`");
        return ReadRows<CompletedAchievementRow>(result, ReadCompletedAchievement);
    }

    static AchievementHolderRow ReadAchievementHolder(Field* fields)
    {
        AchievementHolderRow row;
        row.achievement = fields[0].GetUInt32();
        row.guid = fields[1].GetUInt32();
        return row;
    }

    /// The ids as an SQL list, comma between them.
    static std::string ListOf(std::vector<uint32> const& achievements)
    {
        std::string ids;
        for (uint32 achievement : achievements)
        {
            ids += (ids.empty() ? "" : ",") + std::to_string(achievement);
        }
        return ids;
    }

    std::vector<AchievementHolderRow> QueryHolders(std::vector<uint32> const& achievements)
    {
        if (achievements.empty())
        {
            return std::vector<AchievementHolderRow>();
        }

        std::string const ids = ListOf(achievements);
        QueryResult* result = CharacterDatabase.PQuery("SELECT `achievement`, `guid` FROM `character_achievement` WHERE `achievement` IN (%s)", ids.c_str());
        return ReadRows<AchievementHolderRow>(result, ReadAchievementHolder);
    }

    static AchievementCriteriaProgressRow ReadAchievementCriteriaProgress(Field* fields)
    {
        AchievementCriteriaProgressRow row;
        row.criteria = fields[0].GetUInt32();
        return row;
    }

    std::vector<AchievementCriteriaProgressRow> QueryProgressCriteria()
    {
        QueryResult* result = CharacterDatabase.Query("SELECT DISTINCT `criteria` FROM `character_achievement_progress`");
        return ReadRows<AchievementCriteriaProgressRow>(result, ReadAchievementCriteriaProgress);
    }

    void PassToRealm(uint32 guid, std::vector<uint32> const& achievements)
    {
        if (achievements.empty())
        {
            return;
        }
        CharacterDatabase.PExecute("UPDATE IGNORE `character_achievement` SET `guid` = 0 WHERE `guid` = %u AND `achievement` IN (%s)",
                                   guid, ListOf(achievements).c_str());
    }

    void DeleteAllOf(uint32 guid)
    {
        CharacterDatabase.BeginTransaction();
        CharacterDatabase.PExecute("DELETE FROM `character_achievement` WHERE `guid` = %u", guid);
        CharacterDatabase.PExecute("DELETE FROM `character_achievement_progress` WHERE `guid` = %u", guid);
        CharacterDatabase.CommitTransaction();
    }

    void ReplaceCompleted(uint32 guid, uint32 achievement, uint64 date)
    {
        static SqlStatementID delComplAchievements ;
        static SqlStatementID insComplAchievements ;

        SqlStatement stmt = CharacterDatabase.CreateStatement(delComplAchievements, "DELETE FROM `character_achievement` WHERE `guid` = ? AND `achievement` = ?");
        stmt.PExecute(guid, achievement);

        stmt = CharacterDatabase.CreateStatement(insComplAchievements, "INSERT INTO `character_achievement` (`guid`, `achievement`, `date`) VALUES (?, ?, ?)");
        stmt.PExecute(guid, achievement, date);
    }

    void DeleteCompleted(uint32 guid, uint32 achievement)
    {
        CharacterDatabase.PExecute("DELETE FROM `character_achievement` WHERE `guid` = %u AND `achievement` = %u",
                                   guid, achievement);
    }

    void DeleteProgress(uint32 guid, uint32 criteria)
    {
        static SqlStatementID delProgress ;
        SqlStatement stmt = CharacterDatabase.CreateStatement(delProgress, "DELETE FROM `character_achievement_progress` WHERE `guid` = ? AND `criteria` = ?");
        stmt.PExecute(guid, criteria);
    }

    void InsertProgress(uint32 guid, uint32 criteria, uint32 counter, uint64 date, uint64 started)
    {
        static SqlStatementID insProgress ;
        SqlStatement stmt = CharacterDatabase.CreateStatement(insProgress, "INSERT INTO `character_achievement_progress` (`guid`, `criteria`, `counter`, `date`, `started`) VALUES (?, ?, ?, ?, ?)");
        stmt.addUInt32(guid);
        stmt.addUInt32(criteria);
        stmt.addUInt32(counter);
        stmt.addUInt64(date);
        stmt.addUInt64(started);
        stmt.Execute();
    }
}
