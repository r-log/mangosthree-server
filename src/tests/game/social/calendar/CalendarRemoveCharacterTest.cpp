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

/// A deleted character's calendar events and invitations leave the database with him, not only the
/// manager's memory.

#include "support/TestHarness.h"
#include "support/FakeDatabase.h"
#include "Database/DatabaseEnv.h"
#include "Database/SqlOperations.h"
#include "social/calendar/Calendar.h"

#include <string>
#include <vector>

TEST(CalendarMgr_RemovePlayerCalendarDeletesRows)
{
    FakeConnection query(CharacterDatabase);
    FakeConnection async(CharacterDatabase);
    SqlResultQueue results;
    AttachedFakes attached(CharacterDatabase, &query, &async, &results, /*asyncWrites*/ true);

    query.Answer("SELECT `eventId`", {
        {"1", "42", "0", "0", "0", "-1", "100", "mine", ""},
        {"2", "7", "0", "0", "0", "-1", "100", "his", ""},
    });
    query.Answer("SELECT `inviteId`", {
        {"1", "1", "42", "42", "0", "0", "0"},
        {"2", "2", "42", "7", "0", "0", "0"},
        {"3", "2", "7", "7", "0", "0", "0"},
    });
    sCalendarMgr.LoadCalendarsFromDB();
    CharacterDatabase.ExecuteQueuedForTest();
    size_t const seen = async.executed.size();

    sCalendarMgr.RemovePlayerCalendar(ObjectGuid(HIGHGUID_PLAYER, uint32(42)));
    CharacterDatabase.ExecuteQueuedForTest();

    REQUIRE(async.executed.size() == seen + 3);
    CHECK_STR(async.executed[seen], "DELETE FROM `calendar_events` WHERE `eventId` = 1");
    CHECK_STR(async.executed[seen + 1], "DELETE FROM `calendar_invites` WHERE `inviteId` = 1");
    CHECK_STR(async.executed[seen + 2], "DELETE FROM `calendar_invites` WHERE `inviteId` = 2");

    sCalendarMgr.RemovePlayerCalendar(ObjectGuid(HIGHGUID_PLAYER, uint32(7)));
    CharacterDatabase.ExecuteQueuedForTest();
}
