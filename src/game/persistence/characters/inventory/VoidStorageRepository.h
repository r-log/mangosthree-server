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

#ifndef MANGOS_H_VOIDSTORAGEREPOSITORY
#define MANGOS_H_VOIDSTORAGEREPOSITORY

#include "Platform/Define.h"

#include <vector>

class SqlQueryHolder;

/// One `character_void_storage` row.
struct VoidStorageRow
{
    uint64 id = 0;
    uint32 entry = 0;
    uint32 slot = 0;
    uint64 creator = 0;
    int32 randomProperty = 0;
    uint32 suffixFactor = 0;
};

/// A character's void storage rows. Every write is queued, and one called inside
/// CharacterTransaction joins it.
namespace VoidStorageRepository
{
    /// Reads a holder slot's rows: itemId, itemEntry, slot, creatorGuid, randomProperty, suffixFactor.
    std::vector<VoidStorageRow> ReadHolder(SqlQueryHolder* holder, size_t slot);

    void Insert(uint32 playerGuid, VoidStorageRow const& row);

    void Delete(uint64 id);

    void SetSlot(uint64 id, uint32 slot);

    /// Reads the highest storage item id, synchronously, at start-up; NextId answers past it.
    void LoadNextId();

    /// The id a newly stored item takes, its row's key: unique over every character's storage.
    uint64 NextId();
}

#endif
