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

#ifndef MANGOS_H_REFORGERULES
#define MANGOS_H_REFORGERULES

#include "Platform/Define.h"

struct ItemReforgeEntry;

/// What the 4.3.4 client allows at the reforger, moves and charges, so that the server answers as its window shows.
namespace ReforgeRules
{
    constexpr uint32 MIN_ITEM_LEVEL = 200;          ///< a lower item is not reforged
    constexpr uint32 MIN_COST = 10000;              ///< copper: the least a sell price charges
    constexpr uint32 COST_WITHOUT_SELL_PRICE = 100000; ///< copper: an item that sells for nothing

    /// What a reforge takes from the source stat and gives to the target stat.
    struct Amounts
    {
        int32 removed;
        int32 added;
    };

    /// Each amount is cut to a whole number on its own: removed first, added from the cut removed.
    Amounts Moved(int32 sourceValue, float sourceMultiplier, float targetMultiplier);

    enum class Refusal : uint8
    {
        None,
        ItemTooLow,
        NoSourceStat,
        NothingMoved,
        HasTargetStat
    };

    /// `sourceValue` and `targetValue` are the item's own amounts of the two stats, from its template or its random
    /// property or suffix.
    Refusal Check(uint32 itemLevel, int32 sourceValue, int32 targetValue, ItemReforgeEntry const& reforge);

    /// The price of a reforge of an item with this sell price. Restoring is free.
    uint32 Cost(uint32 sellPrice);
}

#endif
