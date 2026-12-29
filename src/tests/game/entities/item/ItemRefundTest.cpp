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

/// The item refund: the two hours of played time, what an extended cost gives back, the result and
/// expiry packets byte for byte, and the repository's statements.

#include "support/TestHarness.h"
#include "support/FakeDatabase.h"
#include "Database/DatabaseEnv.h"
#include "Database/TickGuard.h"
#include "data/dbc/DB2Structure.h"
#include "entities/item/ItemRefund.h"
#include "persistence/characters/inventory/ItemRefundRepository.h"
#include "session/packets/entities/ItemRefundPackets.h"
#include "Opcodes.h"
#include "WorldPacket.h"

#include <string>
#include <vector>

TEST(ItemRefund_RunsOutAfterTwoHoursPlayed)
{
    CHECK(!ItemRefundRules::Expired(1000, 1000));
    CHECK(!ItemRefundRules::Expired(1000, 1000 + 7199));
    CHECK(ItemRefundRules::Expired(1000, 1000 + 7200));
    // A buyer who has played less than at the purchase holds no right.
    CHECK(ItemRefundRules::Expired(1000, 999));
}

TEST(ItemRefund_GivesBackWhatWasTaken)
{
    ItemExtendedCostEntry entry = {};
    entry.ItemID[1] = 47241;
    entry.ItemCount[1] = 3;
    entry.CurrencyID[0] = 395;
    entry.CurrencyCount[0] = 2500;
    entry.CurrencyID[2] = 390;
    entry.CurrencyCount[2] = 900;
    entry.Flags = ITEM_EXTENDED_COST_FLAG_SEASON_IN_INDEX_2;    // a season total: required, not taken

    ItemRefundRules::Cost const cost = ItemRefundRules::CostOf(entry, 12345);
    CHECK_EQ(cost.money, uint64(12345));
    CHECK_EQ(cost.items[1].id, uint32(47241));
    CHECK_EQ(cost.items[1].count, uint32(3));
    CHECK_EQ(cost.items[0].id, uint32(0));
    CHECK_EQ(cost.currencies[0].id, uint32(395));
    CHECK_EQ(cost.currencies[0].count, uint32(2500));
    CHECK_EQ(cost.currencies[2].id, uint32(0));
    CHECK_EQ(cost.currencies[2].count, uint32(0));
}

TEST(ItemRefund_PacketsAsTheClientReadsThem)
{
    // Guid bytes 05 01 and six zeros; a zero byte is not sent, the others are sent xor 1.
    ObjectGuid const item(uint64(0x0105));

    WorldPacket failed;
    ItemRefundPackets::BuildResult(failed, item, ItemRefundRules::RESULT_BAGS_FULL, NULL);
    CHECK_EQ(failed.GetOpcode(), uint16(SMSG_ITEM_PURCHASE_REFUND_RESULT));
    CHECK_STR(testing::BytesToHex(failed.contents(), failed.size()), "2400040009");

    ItemRefundRules::Cost cost;
    cost.money = 7;
    cost.currencies[0] = { 395, 25 };
    WorldPacket done;
    ItemRefundPackets::BuildResult(done, item, ItemRefundRules::RESULT_OK, &cost);
    // two mask bytes, five currencies, the money, five items, the two guid bytes and the result
    REQUIRE(done.size() == size_t(2 + 5 * 8 + 4 + 5 * 8 + 2 + 1));
    CHECK_STR(testing::BytesToHex(done.contents(), 14), "2480190000008b01000000000000");

    WorldPacket expired;
    ItemRefundPackets::BuildExpired(expired, item);
    CHECK_EQ(expired.GetOpcode(), uint16(SMSG_ITEM_EXPIRE_PURCHASE_REFUND));
    CHECK_STR(testing::BytesToHex(expired.contents(), expired.size()), "420004");
}

TEST(ItemRefundRepository_Writes)
{
    FakeConnection query(CharacterDatabase);
    FakeConnection async(CharacterDatabase);
    SqlResultQueue results;
    AttachedFakes attached(CharacterDatabase, &query, &async, &results, /*asyncWrites*/ true);
    TickGuard::ResetViolations();

    ItemRefundRow row;
    row.itemGuid = 77;
    row.playerGuid = 42;
    row.itemEntry = 6948;
    row.playedTime = 3600;
    row.money = 5000000000ull;
    row.extendedCost = 3872;
    {
        TickGuard::Scope scope;
        ItemRefundRepository::Insert(row);
        ItemRefundRepository::Delete(78);
        CHECK_EQ(TickGuard::Violations(), 0u);
    }
    CharacterDatabase.ExecuteQueuedForTest();
    REQUIRE(async.executed.size() == size_t(2));
    CHECK_STR(async.executed[0],
              "INSERT INTO `character_item_refund` (`itemGuid`,`playerGuid`,`itemEntry`,`playedTime`,"
              "`paidMoney`,`paidExtendedCost`) VALUES ('77', '42', '6948', '3600', '5000000000', '3872')");
    CHECK_STR(async.executed[1], "DELETE FROM `character_item_refund` WHERE `itemGuid` = '78'");
}
