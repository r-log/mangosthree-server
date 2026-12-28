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

/// A deleted character's auctions end and his bids on other auctions are dropped, in memory and in
/// the database.

#include "support/TestHarness.h"
#include "support/FakeDatabase.h"
#include "Database/DatabaseEnv.h"
#include "Database/SqlOperations.h"
#include "economy/AuctionHouseMgr.h"

#include <string>
#include <vector>

namespace
{
    AuctionEntry* MakeAuction(uint32 id, uint32 owner, uint32 bidder, uint64 bid)
    {
        AuctionEntry* auction = new AuctionEntry();
        auction->Id = id;
        auction->itemGuidLow = 900 + id;
        auction->owner = owner;
        auction->bidder = bidder;
        auction->bid = bid;
        return auction;
    }
}

TEST(AuctionHouseMgr_RemoveCharacter)
{
    FakeConnection query(CharacterDatabase);
    FakeConnection async(CharacterDatabase);
    SqlResultQueue results;
    AttachedFakes attached(CharacterDatabase, &query, &async, &results, /*asyncWrites*/ true);

    AuctionHouseObject* house = sAuctionMgr.GetAuctionsMap(AUCTION_HOUSE_NEUTRAL);
    house->AddAuction(MakeAuction(1, 42, 0, 0));
    house->AddAuction(MakeAuction(2, 7, 42, 500));
    house->AddAuction(MakeAuction(3, 7, 9, 100));

    sAuctionMgr.RemoveCharacter(42);
    CharacterDatabase.ExecuteQueuedForTest();

    CHECK(house->GetAuction(1) == NULL);
    REQUIRE(house->GetAuction(2) != NULL);
    CHECK_EQ(house->GetAuction(2)->bidder, 0u);
    CHECK_EQ(house->GetAuction(2)->bid, uint64(0));
    REQUIRE(house->GetAuction(3) != NULL);
    CHECK_EQ(house->GetAuction(3)->bidder, 9u);
    REQUIRE(async.executed.size() == size_t(2));
    CHECK_STR(async.executed[0], "DELETE FROM `auction` WHERE `id` = '1'");
    CHECK_STR(async.executed[1], "UPDATE `auction` SET `buyguid` = '0', `lastbid` = '0' WHERE `id` = '2'");

    for (uint32 id = 2; id <= 3; ++id)
    {
        AuctionEntry* auction = house->GetAuction(id);
        house->RemoveAuction(id);
        delete auction;
    }
}
