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
 * @file VoidStorageRules.cpp
 * @brief The deposit and transfer rules of the void storage.
 */

#include "VoidStorageRules.h"
#include "VoidStorage.h"

#include <algorithm>
#include <vector>

namespace VoidStorageRules
{
    bool CanDeposit(DepositFacts const& item)
    {
        return item.carried && !item.inTrade && !item.hasLoot && !item.wrapped && !item.stackable && item.bound &&
               !item.letter && !item.filledBag && !item.damaged && !item.usedCharges && !item.questBound &&
               !item.limitedCategory && !item.unique && !item.lootable && !item.conjured && !item.holiday &&
               !item.timed;
    }

    uint64 DepositCost(std::size_t deposits)
    {
        return DEPOSIT_COST * uint64(deposits);
    }

    static bool HasDuplicate(std::vector<uint64> ids)
    {
        std::sort(ids.begin(), ids.end());
        return std::adjacent_find(ids.begin(), ids.end()) != ids.end();
    }

    Result CheckTransfer(TransferFacts const& request)
    {
        std::size_t const deposits = request.deposits.size();
        std::size_t const withdrawals = request.withdrawals.size();

        if ((!deposits && !withdrawals) || deposits > MAX_DEPOSITS || withdrawals > MAX_WITHDRAWALS ||
            HasDuplicate(request.deposits) || HasDuplicate(request.withdrawals) || withdrawals > request.stored)
        {
            return RESULT_INTERNAL_ERROR;
        }

        if (request.stored - withdrawals + deposits > VoidStorage::SLOTS)
        {
            return RESULT_STORAGE_FULL;
        }

        if (request.money < DepositCost(deposits))
        {
            return RESULT_NOT_ENOUGH_MONEY;
        }

        return RESULT_OK;
    }
}
