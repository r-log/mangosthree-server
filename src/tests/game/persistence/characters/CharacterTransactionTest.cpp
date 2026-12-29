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

/// A character database transaction that fails is told of the characters it carries, and one
/// character's transactions can be dropped while others are sent.

#include "support/TestHarness.h"
#include "support/FakeDatabase.h"
#include "Database/DatabaseEnv.h"
#include "persistence/characters/CharacterTransaction.h"

#include <utility>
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

        Db() : query(CharacterDatabase), async(CharacterDatabase),
            attached(CharacterDatabase, &query, &async, &results, /*asyncWrites*/ true)
        {
            async.recordTransactions = true;
            CharacterTransaction::TakeFailed();
        }

        void Write(uint32 first, uint32 second, char const* statement)
        {
            CharacterTransaction::Begin();
            if (first)
            {
                CharacterTransaction::Carries(first);
            }
            if (second)
            {
                CharacterTransaction::Carries(second);
            }
            CharacterDatabase.PExecute("UPDATE `characters` SET `money` = '1'");
            CharacterDatabase.PExecute("%s", statement);
            CharacterTransaction::Commit();
        }
    };
}

TEST(CharacterTransaction_AFailureIsToldOfItsCharacters)
{
    Db db;
    db.async.failPrefix = "BROKEN";
    db.Write(42, 43, "BROKEN");
    db.Write(7, 0, "BROKEN");
    db.Write(9, 0, "DELETE FROM `corpse`");
    db.Write(0, 0, "BROKEN");
    // Only the delay thread's run tells.
    CHECK(CharacterTransaction::TakeFailed().empty());
    CharacterDatabase.ExecuteQueuedForTest();
    CHECK(CharacterTransaction::TakeFailed() == std::vector<uint32>({ 7, 42, 43 }));
    // Once each.
    CHECK(CharacterTransaction::TakeFailed().empty());
}

TEST(CharacterTransaction_DroppingDropsThatCharacterAlone)
{
    Db db;
    {
        CharacterTransaction::Dropping const drop(42);
        db.Write(42, 0, "DELETE FROM `corpse`");
        db.Write(43, 42, "DELETE FROM `corpse`");
        CharacterDatabase.ExecuteQueuedForTest();
        CHECK(db.async.executed.empty());
        db.Write(43, 0, "DELETE FROM `corpse`");
        CharacterDatabase.ExecuteQueuedForTest();
        CHECK_EQ(db.async.executed.size(), size_t(4));
    }
    db.Write(42, 0, "DELETE FROM `corpse`");
    CharacterDatabase.ExecuteQueuedForTest();
    CHECK_EQ(db.async.executed.size(), size_t(8));
}

TEST(CharacterTransaction_AFailureRunsItsUndoAndASuccessDoesNot)
{
    Db db;
    db.async.failPrefix = "BROKEN";
    int failed = 0;
    int sent = 0;
    for (auto const& [statement, count] : { std::make_pair("BROKEN", &failed), std::make_pair("DELETE FROM `corpse`", &sent) })
    {
        CharacterTransaction::Begin();
        CharacterTransaction::OnFailure([count = count] { ++*count; });
        CharacterDatabase.PExecute("%s", statement);
        CharacterTransaction::Commit();
    }
    CharacterDatabase.ExecuteQueuedForTest();
    for (auto const& undo : CharacterTransaction::TakeFailureUndos())
    {
        undo();
    }
    CHECK_EQ(failed, 1);
    CHECK_EQ(sent, 0);
    // Handed out once.
    CHECK(CharacterTransaction::TakeFailureUndos().empty());
}

TEST(CharacterTransaction_ABeginInsideOneJoinsIt)
{
    Db db;
    db.async.failPrefix = "BROKEN";
    CharacterTransaction::Begin();
    CharacterTransaction::Carries(42);
    // A step that saves on its own, made part of the whole.
    db.Write(43, 0, "DELETE FROM `corpse`");
    CharacterDatabase.ExecuteQueuedForTest();
    CHECK(db.async.executed.empty());
    CharacterDatabase.PExecute("BROKEN");
    CharacterTransaction::Commit();
    CharacterDatabase.ExecuteQueuedForTest();
    // The one failure is both characters'.
    CHECK(CharacterTransaction::TakeFailed() == std::vector<uint32>({ 42, 43 }));
}

TEST(CharacterTransaction_OneLeftOpenIsClosedAndSent)
{
    Db db;
    CHECK(!CharacterTransaction::CloseLeaked());
    CharacterTransaction::Begin();
    CharacterTransaction::Begin();      // joined, and neither is committed
    CharacterDatabase.PExecute("DELETE FROM `corpse`");
    CHECK(CharacterTransaction::CloseLeaked());
    CharacterDatabase.ExecuteQueuedForTest();
    size_t const sent = db.async.executed.size();
    CHECK(sent > 0);
    // The thread's next writes are sent again.
    db.Write(42, 0, "DELETE FROM `corpse`");
    CharacterDatabase.ExecuteQueuedForTest();
    CHECK(db.async.executed.size() > sent);
    CHECK(!CharacterTransaction::CloseLeaked());
}
