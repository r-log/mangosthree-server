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

#ifndef MANGOS_H_QUESTCONTESTREPOSITORY
#define MANGOS_H_QUESTCONTESTREPOSITORY

#include "Platform/Define.h"

#include <vector>

/// One `quest_contest_winner` row.
struct QuestContestWinnerRow
{
    uint32 quest = 0;
    uint32 guid = 0;
    uint64 time = 0;
};

/// The winners of the quest contests (`quest_contest_winner`): the start-up read and both writes run
/// synchronously, a contest being won once a week, so a winner is stored before his reward is.
namespace QuestContestRepository
{
    /// Selects every contest's winner.
    std::vector<QuestContestWinnerRow> QueryWinners();

    /// Writes the winner of a contest quest, in the place of an earlier one.
    void SaveWinner(uint32 quest, uint32 guid, uint64 time);

    /// Deletes the winner of a contest quest.
    void DeleteWinner(uint32 quest);
}

#endif
