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

#include "QuestContestRepository.h"
#include "Database/DatabaseEnv.h"
#include "persistence/RowReader.h"

#include <vector>

namespace QuestContestRepository
{
    std::vector<QuestContestWinnerRow> QueryWinners()
    {
        QueryResult* result = CharacterDatabase.Query("SELECT `quest`, `guid`, `time` FROM `quest_contest_winner`");
        return ReadRows<QuestContestWinnerRow>(result, [](Field* fields)
        {
            QuestContestWinnerRow row;
            row.quest = fields[0].GetUInt32();
            row.guid = fields[1].GetUInt32();
            row.time = fields[2].GetUInt64();
            return row;
        });
    }

    void SaveWinner(uint32 quest, uint32 guid, uint64 time)
    {
        CharacterDatabase.DirectPExecute("REPLACE INTO `quest_contest_winner` (`quest`, `guid`, `time`) VALUES (%u, %u, " UI64FMTD ")",
                                         quest, guid, time);
    }

    void DeleteWinner(uint32 quest)
    {
        CharacterDatabase.DirectPExecute("DELETE FROM `quest_contest_winner` WHERE `quest` = %u", quest);
    }
}
