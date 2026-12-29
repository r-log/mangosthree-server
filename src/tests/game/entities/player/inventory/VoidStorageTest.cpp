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

/// The void storage's slots and its deposit and transfer rules.

#include "support/TestHarness.h"
#include "entities/player/inventory/VoidStorage.h"
#include "entities/player/inventory/VoidStorageRules.h"

#include <vector>

namespace
{
    VoidStorageItem Item(uint64 id)
    {
        VoidStorageItem item;
        item.id = id;
        item.entry = 6948;
        return item;
    }

    VoidStorageRules::TransferFacts Request(std::vector<uint64> deposits, std::vector<uint64> withdrawals,
                                            uint32 stored, uint64 money)
    {
        VoidStorageRules::TransferFacts facts;
        facts.deposits = deposits;
        facts.withdrawals = withdrawals;
        facts.stored = stored;
        facts.money = money;
        return facts;
    }
}

TEST(VoidStorage_LoadIgnoresAnUnknownOrTakenSlotAndARepeatedId)
{
    VoidStorage storage;
    CHECK(storage.Load(79, Item(1)));
    CHECK(!storage.Load(80, Item(2)));
    CHECK(!storage.Load(79, Item(2)));
    CHECK(!storage.Load(0, Item(1)));
    CHECK(!storage.Load(0, Item(0)));
    CHECK_EQ(storage.Count(), 1u);
    CHECK(storage.At(80) == NULL);
}

namespace
{
    VoidStorageSlot Saved(uint32 slot, uint64 id, uint32 entry = 6948)
    {
        VoidStorageSlot row;
        row.slot = slot;
        row.item = Item(id);
        row.item.entry = entry;
        return row;
    }

    bool Known(uint32 entry) { return entry == 6948; }
}

TEST(VoidStorage_LoadMovesARowWhoseSlotIsNotFree)
{
    VoidStorage storage;
    // Rows come in slot order: two in slot 0, one past the last slot, one in slot 1.
    VoidStorageLoad const load = storage.Load({ Saved(0, 1), Saved(0, 2), Saved(1, 3), Saved(200, 4) }, Known);
    CHECK_EQ(storage.SlotOf(1).value_or(99), 0u);
    CHECK_EQ(storage.SlotOf(3).value_or(99), 1u);
    CHECK_EQ(storage.SlotOf(2).value_or(99), 2u);
    CHECK_EQ(storage.SlotOf(4).value_or(99), 3u);
    REQUIRE(load.moved.size() == 2);
    CHECK_EQ(load.moved[0].item.id, uint64(2));
    CHECK_EQ(load.moved[0].slot, 2u);
    CHECK_EQ(load.moved[1].slot, 3u);
    CHECK(load.unknown.empty() && load.leftOut.empty());
}

TEST(VoidStorage_AnUnknownRowKeepsItsSlotFromUse)
{
    VoidStorage storage;
    // A known and an unknown row name slot 0: the unknown one keeps it, wherever it comes.
    VoidStorageLoad const load = storage.Load({ Saved(0, 1), Saved(0, 2, 7), Saved(0, 3, 7) }, Known);
    CHECK_EQ(load.unknown.size(), 2u);
    // The first keeps slot 0, the known row takes the first free one, the second unknown row the next.
    CHECK_EQ(storage.SlotOf(1).value_or(99), 1u);
    CHECK(storage.At(0) == NULL && storage.At(2) == NULL);
    CHECK_EQ(storage.Count(), 1u);
    CHECK_EQ(storage.Used(), 3u);

    CHECK(!storage.Load(0, Item(9)));
    CHECK(!storage.Move(1, 0).has_value());
    CHECK_EQ(storage.SlotOf(1).value_or(99), 1u);
    CHECK_EQ(storage.Add(Item(9)).value_or(99), 3u);

    uint64 id = 10;
    while (storage.Add(Item(id++)))
    {
    }
    CHECK_EQ(storage.Count(), VoidStorage::SLOTS - 2);
    CHECK_EQ(storage.Used(), VoidStorage::SLOTS);
}

TEST(VoidStorage_LoadLeavesOutWhatNoSlotTakes)
{
    VoidStorage storage;
    std::vector<VoidStorageSlot> rows;
    for (uint32 i = 0; i < VoidStorage::SLOTS; ++i)
    {
        rows.push_back(Saved(i, i + 1));
    }
    rows.push_back(Saved(5, 100));
    rows.push_back(Saved(6, 101, 7));
    VoidStorageLoad const load = storage.Load(rows, Known);
    // The unknown row keeps slot 6, so the known row saved there has no slot either.
    CHECK_EQ(storage.Used(), VoidStorage::SLOTS);
    CHECK(load.moved.empty());
    CHECK_EQ(load.leftOut.size(), 2u);
}

TEST(VoidStorage_AddFillsTheLowestSlotUntilFull)
{
    VoidStorage storage;
    for (uint64 id = 1; id <= VoidStorage::SLOTS; ++id)
    {
        CHECK(storage.Add(Item(id)).has_value());
    }
    CHECK(!storage.Add(Item(100)).has_value());
    CHECK(storage.Remove(3));
    CHECK(!storage.Remove(3));
    CHECK_EQ(storage.Add(Item(100)).value_or(99), 2u);
}

TEST(VoidStorage_MoveToAnEmptySlotAndSwap)
{
    VoidStorage storage;
    storage.Load(0, Item(1));
    storage.Load(1, Item(2));

    CHECK_EQ(storage.Move(1, 5).value_or(99), 0u);
    CHECK(storage.At(0) == NULL);
    CHECK_EQ(storage.SlotOf(1).value_or(99), 5u);

    CHECK_EQ(storage.Move(1, 1).value_or(99), 5u);
    CHECK_EQ(storage.SlotOf(1).value_or(99), 1u);
    CHECK_EQ(storage.SlotOf(2).value_or(99), 5u);

    CHECK(!storage.Move(1, 80).has_value());
    CHECK(!storage.Move(9, 0).has_value());
    CHECK_EQ(storage.Items().size(), 2u);
}

TEST(VoidStorageRules_EveryDepositFactRefuses)
{
    using VoidStorageRules::DepositFacts;
    CHECK(VoidStorageRules::CanDeposit(DepositFacts()));

    bool DepositFacts::* const refusals[] =
    {
        &DepositFacts::inTrade, &DepositFacts::hasLoot, &DepositFacts::wrapped, &DepositFacts::stackable,
        &DepositFacts::letter, &DepositFacts::filledBag, &DepositFacts::damaged, &DepositFacts::usedCharges,
        &DepositFacts::questBound, &DepositFacts::limitedCategory, &DepositFacts::unique, &DepositFacts::lootable,
        &DepositFacts::conjured, &DepositFacts::holiday, &DepositFacts::timed
    };
    for (bool DepositFacts::* fact : refusals)
    {
        DepositFacts item;
        item.*fact = true;
        CHECK(!VoidStorageRules::CanDeposit(item));
    }

    DepositFacts notCarried;
    notCarried.carried = false;
    CHECK(!VoidStorageRules::CanDeposit(notCarried));

    DepositFacts unbound;
    unbound.bound = false;
    CHECK(!VoidStorageRules::CanDeposit(unbound));
}

TEST(VoidStorageRules_Transfer)
{
    using namespace VoidStorageRules;
    CHECK_EQ(DepositCost(9), uint64(2250000));
    CHECK_EQ(CheckTransfer(Request({ 1 }, {}, 0, 250000)), RESULT_OK);
    CHECK_EQ(CheckTransfer(Request({ 1 }, {}, 0, 249999)), RESULT_NOT_ENOUGH_MONEY);
    CHECK_EQ(CheckTransfer(Request({}, { 1 }, 1, 0)), RESULT_OK);
    CHECK_EQ(CheckTransfer(Request({}, {}, 0, 0)), RESULT_INTERNAL_ERROR);
    CHECK_EQ(CheckTransfer(Request({ 1, 1 }, {}, 0, 500000)), RESULT_INTERNAL_ERROR);
    CHECK_EQ(CheckTransfer(Request({}, { 2, 2 }, 2, 0)), RESULT_INTERNAL_ERROR);
    CHECK_EQ(CheckTransfer(Request({ 1, 2, 3, 4, 5, 6, 7, 8, 9, 10 }, {}, 0, 5000000)), RESULT_INTERNAL_ERROR);
    CHECK_EQ(CheckTransfer(Request({}, { 1, 2, 3, 4, 5, 6, 7, 8, 9, 10 }, 20, 0)), RESULT_INTERNAL_ERROR);
    CHECK_EQ(CheckTransfer(Request({ 1 }, {}, 80, 250000)), RESULT_STORAGE_FULL);
    CHECK_EQ(CheckTransfer(Request({ 1 }, { 2 }, 80, 250000)), RESULT_OK);
}
