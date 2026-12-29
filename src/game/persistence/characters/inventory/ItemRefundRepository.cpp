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

/**
 * @file ItemRefundRepository.cpp
 * @brief The `character_item_refund` rows.
 */

#include "ItemRefundRepository.h"
#include "Database/DatabaseEnv.h"
#include "Database/SqlOperations.h"
#include "persistence/RowReader.h"

#include <vector>

namespace ItemRefundRepository
{
    static ItemRefundRow ReadRefund(Field* fields)
    {
        ItemRefundRow row;
        row.itemGuid     = fields[0].GetUInt32();
        row.itemEntry    = fields[1].GetUInt32();
        row.playedTime   = fields[2].GetUInt32();
        row.money        = fields[3].GetUInt64();
        row.extendedCost = fields[4].GetUInt32();
        return row;
    }

    std::vector<ItemRefundRow> ReadHolder(SqlQueryHolder* holder, size_t slot, uint32 playerGuid)
    {
        std::vector<ItemRefundRow> rows = ReadRows<ItemRefundRow>(holder->GetResult(slot), ReadRefund);
        for (ItemRefundRow& row : rows)
        {
            row.playerGuid = playerGuid;
        }
        return rows;
    }

    void Insert(ItemRefundRow const& row)
    {
        static SqlStatementID insRefund;
        SqlStatement stmt = CharacterDatabase.CreateStatement(insRefund,
                            "INSERT INTO `character_item_refund` (`itemGuid`,`playerGuid`,`itemEntry`,`playedTime`,"
                            "`paidMoney`,`paidExtendedCost`) VALUES (?, ?, ?, ?, ?, ?)");
        stmt.addUInt32(row.itemGuid);
        stmt.addUInt32(row.playerGuid);
        stmt.addUInt32(row.itemEntry);
        stmt.addUInt32(row.playedTime);
        stmt.addUInt64(row.money);
        stmt.addUInt32(row.extendedCost);
        stmt.Execute();
    }

    void Delete(uint32 itemGuid)
    {
        static SqlStatementID delRefund;
        SqlStatement stmt = CharacterDatabase.CreateStatement(delRefund, "DELETE FROM `character_item_refund` WHERE `itemGuid` = ?");
        stmt.PExecute(itemGuid);
    }
}
