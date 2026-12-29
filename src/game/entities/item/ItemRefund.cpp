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

/// What a refund returns and when its right runs out.

#include "entities/item/ItemRefund.h"
#include "data/dbc/DB2Structure.h"

namespace ItemRefundRules
{
    bool Expired(uint32 boughtAt, uint32 playedNow)
    {
        return playedNow < boughtAt || playedNow - boughtAt >= REFUND_SECONDS;
    }

    Cost CostOf(ItemExtendedCostEntry const& entry, uint64 money)
    {
        static_assert(SLOTS == MAX_EXTENDED_COST_ITEMS && SLOTS == MAX_EXTENDED_COST_CURRENCIES, "five slots");

        Cost cost;
        cost.money = money;
        for (uint32 i = 0; i < SLOTS; ++i)
        {
            if (entry.ItemID[i])
            {
                cost.items[i] = { entry.ItemID[i], entry.ItemCount[i] };
            }
            if (entry.CurrencyID[i] && !entry.IsSeasonCurrencyRequirement(i))
            {
                cost.currencies[i] = { entry.CurrencyID[i], entry.CurrencyCount[i] };
            }
        }
        return cost;
    }
}
