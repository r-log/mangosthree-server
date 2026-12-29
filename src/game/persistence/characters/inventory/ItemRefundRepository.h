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

#ifndef MANGOS_H_ITEMREFUNDREPOSITORY
#define MANGOS_H_ITEMREFUNDREPOSITORY

#include "Platform/Define.h"

#include <vector>

class SqlQueryHolder;

/// One `character_item_refund` row.
struct ItemRefundRow
{
    uint32 itemGuid = 0;
    uint32 playerGuid = 0;
    uint32 itemEntry = 0;
    uint32 playedTime = 0;
    uint64 money = 0;
    uint32 extendedCost = 0;
};

/// The refund rights of bought items. Every write is queued, and one called inside
/// CharacterTransaction joins it.
namespace ItemRefundRepository
{
    /// Reads a holder slot's rows: itemGuid, itemEntry, playedTime, paidMoney, paidExtendedCost.
    std::vector<ItemRefundRow> ReadHolder(SqlQueryHolder* holder, size_t slot, uint32 playerGuid);

    void Insert(ItemRefundRow const& row);

    void Delete(uint32 itemGuid);
}

#endif
