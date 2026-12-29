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

/// The refund of an item bought for an extended cost: what was paid, by whom and when, and the
/// rules that need no character. The client offers it for two hours of the buyer's played time.

#ifndef MANGOS_H_ITEMREFUND
#define MANGOS_H_ITEMREFUND

#include "Platform/Define.h"

#include <array>

struct ItemExtendedCostEntry;

namespace ItemRefundRules
{
    /// The client's limit, in seconds of played time.
    constexpr uint32 REFUND_SECONDS = 7200;

    /// SMSG_ITEM_PURCHASE_REFUND_RESULT's values; the client shows any other than these two as
    /// "unable to refund".
    enum Result : uint8
    {
        RESULT_OK           = 0,
        RESULT_UNABLE       = 1,
        RESULT_BAGS_FULL    = 9,
        RESULT_CURRENCY_CAP = 10
    };

    constexpr uint32 SLOTS = 5;

    /// A part of a price: an item's entry or a currency's id, and how many. An unused slot is 0.
    struct Part
    {
        uint32 id = 0;
        uint32 count = 0;       ///< a currency's in its stored units
    };

    /// What a purchase took and a refund gives back.
    struct Cost
    {
        uint64 money = 0;
        std::array<Part, SLOTS> items;
        std::array<Part, SLOTS> currencies;
    };

    /// Whether the right of a purchase at `boughtAt` seconds of played time has run out at `playedNow`.
    bool Expired(uint32 boughtAt, uint32 playedNow);

    /// What was taken for an extended cost: its items, its currencies less the season totals
    /// that a purchase only requires, and the money.
    Cost CostOf(ItemExtendedCostEntry const& entry, uint64 money);
}

#endif
