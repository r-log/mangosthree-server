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

/// The void storage's rules: what may be deposited, what a request costs, and whether a whole
/// transfer may go ahead. Pure functions of the facts handed in; nothing here reads a character.

#ifndef MANGOS_H_VOIDSTORAGERULES
#define MANGOS_H_VOIDSTORAGERULES

#include "Platform/Define.h"

#include <cstddef>
#include <vector>

namespace VoidStorageRules
{
    constexpr uint64 UNLOCK_COST = 1000000;     ///< copper
    constexpr uint64 DEPOSIT_COST = 250000;     ///< copper, each item; a withdrawal is free
    constexpr std::size_t MAX_DEPOSITS = 9;     ///< in one request
    constexpr std::size_t MAX_WITHDRAWALS = 9;  ///< in one request

    /// SMSG_VOID_TRANSFER_RESULT, as the client reads it.
    enum Result : uint32
    {
        RESULT_OK               = 0,
        RESULT_INTERNAL_ERROR   = 1,    ///< any refusal the client has no code for
        RESULT_STORAGE_FULL     = 3,
        RESULT_NOT_ENOUGH_MONEY = 6,
        RESULT_BAGS_FULL        = 7
    };

    /// What the rules ask of an item offered for deposit. The defaults are an item that may be kept.
    struct DepositFacts
    {
        bool carried = true;            ///< the character's own, in the backpack or in an equipped bag
        bool inTrade = false;
        bool hasLoot = false;
        bool wrapped = false;
        bool stackable = false;         ///< its template stacks past one
        bool bound = true;              ///< soulbound, or bound by an enchantment
        bool letter = false;            ///< a mail's body made an item
        bool filledBag = false;
        bool damaged = false;           ///< below full durability
        bool usedCharges = false;
        bool questBound = false;
        bool limitedCategory = false;   ///< of a limit category that bounds how many are held
        bool unique = false;            ///< its template has a maximum count
        bool lootable = false;
        bool conjured = false;
        bool holiday = false;
        bool timed = false;             ///< it has a duration
    };

    /// Whether the item may be kept: the client's own list.
    bool CanDeposit(DepositFacts const& item);

    /// A whole request, before anything changes.
    struct TransferFacts
    {
        std::vector<uint64> deposits;       ///< item guids
        std::vector<uint64> withdrawals;    ///< storage ids, each one known to be held
        uint32 stored = 0;                  ///< items the storage holds now
        uint64 money = 0;
    };

    uint64 DepositCost(std::size_t deposits);

    /// The count bounds, a guid or id given twice, the storage's room once the withdrawals are
    /// gone, and the money. The bags' room is the caller's to test.
    Result CheckTransfer(TransferFacts const& request);
}

#endif
