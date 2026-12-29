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

/// The void storage's repository and the unlock's player flag write, on the global CharacterDatabase
/// backed by fakes: every statement with its values substituted as the server would send it to
/// MySQL, the login read's columns, the id counter and the guard that drops a transaction.

#include "support/TestHarness.h"
#include "support/FakeDatabase.h"
#include "Database/DatabaseEnv.h"
#include "Database/TickGuard.h"
#include "persistence/characters/CharacterRepository.h"
#include "persistence/characters/CharacterSaveRepository.h"
#include "persistence/characters/CharacterTransaction.h"
#include "persistence/characters/inventory/ItemRepository.h"
#include "persistence/characters/inventory/VoidStorageRepository.h"

#include <string>
#include <vector>

namespace
{
    /// The fakes on the global character database, asynchronous writes on, transactions recorded.
    struct Db
    {
        FakeConnection query;
        FakeConnection async;
        SqlResultQueue results;
        AttachedFakes attached;
        size_t seen = 0;

        Db() : query(CharacterDatabase), async(CharacterDatabase),
            attached(CharacterDatabase, &query, &async, &results, /*asyncWrites*/ true)
        {
            async.recordTransactions = true;
            TickGuard::ResetViolations();
        }

        std::vector<std::string> Take()
        {
            CharacterDatabase.ExecuteQueuedForTest();
            std::vector<std::string> out(async.executed.begin() + seen, async.executed.end());
            seen = async.executed.size();
            return out;
        }
    };

    void CheckLines(std::vector<std::string> const& got, std::vector<std::string> const& want, int line)
    {
        if (got == want)
        {
            return;
        }
        std::string text = "lines differ (case line " + std::to_string(line) + "): got [";
        for (size_t i = 0; i < got.size(); ++i)
        {
            text += (i ? " | " : "") + got[i];
        }
        text += "] want [";
        for (size_t i = 0; i < want.size(); ++i)
        {
            text += (i ? " | " : "") + want[i];
        }
        testing::ReportFailure(__FILE__, line, text + "]");
    }

    /// A row with a different value in every member.
    VoidStorageRow Row()
    {
        VoidStorageRow row;
        row.id = 5000000001ull;
        row.entry = 6948;
        row.slot = 79;
        row.creator = 6000000002ull;
        row.randomProperty = -37;
        row.suffixFactor = 111;
        return row;
    }
}

TEST(VoidStorageRepository_Writes)
{
    Db db;
    {
        TickGuard::Scope scope;
        VoidStorageRepository::Insert(42, Row());
        VoidStorageRepository::Delete(5000000003ull);
        VoidStorageRepository::SetSlot(5000000004ull, 7);
        CharacterSaveRepository::AddPlayerFlags(16, 42);
        CHECK_EQ(TickGuard::Violations(), 0u);
    }
    CheckLines(db.Take(), {
        "INSERT INTO `character_void_storage` (`itemId`,`playerGuid`,`itemEntry`,`slot`,`creatorGuid`,"
        "`randomProperty`,`suffixFactor`) VALUES ('5000000001', '42', '6948', '79', '6000000002', '-37', '111')",
        "DELETE FROM `character_void_storage` WHERE `itemId` = '5000000003'",
        "UPDATE `character_void_storage` SET `slot` = '7' WHERE `itemId` = '5000000004'",
        "UPDATE `characters` SET `playerFlags` = `playerFlags` | '16' WHERE `guid` = '42'",
    }, __LINE__);
    CHECK_EQ(db.query.executed.size(), size_t(0));
}

// The login holder's statement, and each of its columns in its member; no rows, nothing read.
TEST(VoidStorageRepository_LoginRead)
{
    char const* const select = "SELECT `itemId`, `itemEntry`, `slot`, `creatorGuid`, `randomProperty`, `suffixFactor` "
                               "FROM `character_void_storage` WHERE `playerGuid` = '42' ORDER BY `slot`, `itemId`";
    for (bool empty : { false, true })
    {
        Db db;
        if (!empty)
        {
            db.async.Answer("SELECT `itemId`, `itemEntry`", FakeRows{
                FakeRow{"5000000001", "6948", "79", "6000000002", "-37", "111"},
                FakeRow{"2", "25", "0", "0", "0", "0"},
            });
        }
        std::vector<VoidStorageRow> rows;
        CharacterHolderCallback held = [&rows](SqlQueryHolder* holder)
        {
            rows = VoidStorageRepository::ReadHolder(holder, PLAYER_LOGIN_QUERY_LOADVOIDSTORAGE);
            delete holder;
        };
        SqlQueryHolder* holder = new SqlQueryHolder;
        REQUIRE(CharacterRepository::StageLoginReads(holder, 42, false));
        REQUIRE(CharacterRepository::QueueLoginReads(holder, held));
        std::vector<std::string> const got = db.Take();
        size_t found = 0;
        for (std::string const& statement : got)
        {
            found += statement == select ? 1 : 0;
        }
        CHECK_EQ(found, size_t(1));
        CharacterDatabase.ProcessResultQueue();

        if (empty)
        {
            CHECK(rows.empty());
            continue;
        }
        REQUIRE(rows.size() == size_t(2));
        VoidStorageRow const want = Row();
        CHECK_EQ(rows[0].id, want.id);
        CHECK_EQ(rows[0].entry, want.entry);
        CHECK_EQ(rows[0].slot, want.slot);
        CHECK_EQ(rows[0].creator, want.creator);
        CHECK_EQ(rows[0].randomProperty, want.randomProperty);
        CHECK_EQ(rows[0].suffixFactor, want.suffixFactor);
        CHECK_EQ(rows[1].id, uint64(2));
    }
}

// The counter starts past the highest saved id, at 1 over an empty table, and hands each out once.
TEST(VoidStorageRepository_Ids)
{
    {
        Db db;
        db.query.Answer("SELECT MAX", FakeRows{ FakeRow{"5000000000"} });
        VoidStorageRepository::LoadNextId();
        CheckLines(db.query.executed, { "SELECT MAX(`itemId`) FROM `character_void_storage`" }, __LINE__);
        CHECK_EQ(VoidStorageRepository::NextId(), uint64(5000000001ull));
        CHECK_EQ(VoidStorageRepository::NextId(), uint64(5000000002ull));
    }
    Db db;
    // MAX over no rows is one row with NULL, which reads as 0.
    db.query.Answer("SELECT MAX", FakeRows{ FakeRow{""} });
    VoidStorageRepository::LoadNextId();
    CHECK_EQ(VoidStorageRepository::NextId(), uint64(1));
}

// A transfer's writes, in the order VoidStorageHandlers issues them, leave as one queued item inside
// one transaction. The handler itself needs a character; the harness plays it, with no database.
TEST(VoidStorageRepository_TransferIsOneTransaction)
{
    Db db;
    {
        TickGuard::Scope scope;
        CharacterTransaction::Begin();
        ItemRepository::DropInventoryRow(77);
        ItemRepository::InsertInventoryRow(42, 0, 23, 78, 6948);
        CharacterSaveRepository::SetMoney(2500, 42);
        VoidStorageRepository::Delete(3);
        VoidStorageRepository::Insert(42, Row());
        CHECK_EQ(CharacterDatabase.GetDelayQueueDepth(), size_t(0));
        CharacterTransaction::Commit();
        CHECK_EQ(CharacterDatabase.GetDelayQueueDepth(), size_t(1));
        CHECK_EQ(TickGuard::Violations(), 0u);
    }
    std::vector<std::string> const got = db.Take();
    REQUIRE(got.size() == size_t(7));
    CHECK_STR(got[0], "BEGIN");
    CHECK(got[1].find("`character_inventory`") != std::string::npos);
    CHECK(got[2].find("INSERT INTO `character_inventory`") == 0);
    CHECK(got[3].find("UPDATE `characters` SET `money`") == 0);
    CHECK(got[4].find("DELETE FROM `character_void_storage`") == 0);
    CHECK(got[5].find("INSERT INTO `character_void_storage`") == 0);
    CHECK_STR(got[6], "COMMIT");
}

// While the guard lives a commit drops the transaction; leaving its scope by an exception ends it.
TEST(CharacterTransaction_DiscardingEndsWithItsScope)
{
    Db db;
    try
    {
        CharacterTransaction::Discarding const discard;
        CharacterTransaction::Begin();
        VoidStorageRepository::Delete(1);
        CharacterTransaction::Commit();
        CHECK_EQ(CharacterDatabase.GetDelayQueueDepth(), size_t(0));
        throw 1;
    }
    catch (int)
    {
    }
    CharacterTransaction::Begin();
    VoidStorageRepository::Delete(2);
    CharacterTransaction::Commit();
    CheckLines(db.Take(), { "BEGIN", "DELETE FROM `character_void_storage` WHERE `itemId` = '2'", "COMMIT" }, __LINE__);
}
