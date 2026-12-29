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
 * @file VoidStorageRepository.cpp
 * @brief The `character_void_storage` rows.
 */

#include "VoidStorageRepository.h"
#include "Database/DatabaseEnv.h"
#include "Database/SqlOperations.h"
#include "persistence/RowReader.h"

#include <atomic>
#include <optional>
#include <vector>

namespace VoidStorageRepository
{
    static std::atomic<uint64> s_nextId{1};

    static VoidStorageRow ReadVoidStorage(Field* fields)
    {
        VoidStorageRow row;
        row.id             = fields[0].GetUInt64();
        row.entry          = fields[1].GetUInt32();
        row.slot           = fields[2].GetUInt32();
        row.creator        = fields[3].GetUInt64();
        row.randomProperty = fields[4].GetInt32();
        row.suffixFactor   = fields[5].GetUInt32();
        return row;
    }

    std::vector<VoidStorageRow> ReadHolder(SqlQueryHolder* holder, size_t slot)
    {
        return ReadRows<VoidStorageRow>(holder->GetResult(slot), ReadVoidStorage);
    }

    void Insert(uint32 playerGuid, VoidStorageRow const& row)
    {
        static SqlStatementID insItem;
        SqlStatement stmt = CharacterDatabase.CreateStatement(insItem,
                            "INSERT INTO `character_void_storage` (`itemId`,`playerGuid`,`itemEntry`,`slot`,`creatorGuid`,"
                            "`randomProperty`,`suffixFactor`) VALUES (?, ?, ?, ?, ?, ?, ?)");
        stmt.addUInt64(row.id);
        stmt.addUInt32(playerGuid);
        stmt.addUInt32(row.entry);
        stmt.addUInt8(uint8(row.slot));
        stmt.addUInt64(row.creator);
        stmt.addInt32(row.randomProperty);
        stmt.addUInt32(row.suffixFactor);
        stmt.Execute();
    }

    void Delete(uint64 id)
    {
        static SqlStatementID delItem;
        SqlStatement stmt = CharacterDatabase.CreateStatement(delItem, "DELETE FROM `character_void_storage` WHERE `itemId` = ?");
        stmt.PExecute(id);
    }

    void SetSlot(uint64 id, uint32 slot)
    {
        static SqlStatementID updSlot;
        SqlStatement stmt = CharacterDatabase.CreateStatement(updSlot, "UPDATE `character_void_storage` SET `slot` = ? WHERE `itemId` = ?");
        stmt.addUInt8(uint8(slot));
        stmt.addUInt64(id);
        stmt.Execute();
    }

    void LoadNextId()
    {
        QueryResult* result = CharacterDatabase.Query("SELECT MAX(`itemId`) FROM `character_void_storage`");
        if (std::optional<uint64> highest = ReadRow<uint64>(result, [](Field* fields) { return fields[0].GetUInt64(); }))
        {
            s_nextId = *highest + 1;
        }
    }

    uint64 NextId()
    {
        return s_nextId++;
    }
}
