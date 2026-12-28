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

/// The group list ends at the raid difficulty and one byte after it, as the client reads it: nothing follows the
/// loot settings' three trailing bytes.

#include "support/TestHarness.h"
#include "data/stores/CharacterCache.h"
#include "social/groups/Group.h"
#include "persistence/characters/social/GroupRepository.h"
#include "session/packets/social/GroupPackets.h"
#include "data/dbc/SharedDefines.h"
#include "WorldPacket.h"

namespace
{
    void Cache(uint32 guidLow, char const* name)
    {
        CharacterCacheEntry entry;
        entry.guid        = ObjectGuid(HIGHGUID_PLAYER, guidLow);
        entry.accountId   = guidLow;
        entry.name        = name;
        entry.race        = RACE_HUMAN;
        entry.playerClass = CLASS_WARRIOR;
        entry.level       = 85;
        sCharacterCache.Add(entry);
    }
}

TEST(GroupList_EndsAtTheLootSettingsAndDifficulties)
{
    sCharacterCache.Clear();
    Cache(4101, "Leader");
    Cache(4102, "Member");

    GroupDataRow row;
    row.groupId = 7;
    row.leaderGuid = 4101;
    Group group;
    CHECK(group.LoadGroupFromDB(row));
    CHECK(group.LoadMemberFromDB(4101, 0, false));
    CHECK(group.LoadMemberFromDB(4102, 0, false));

    WorldPacket packet;
    BuildGroupListPacket(packet, group, group.GetMemberSlots().front(), 0, 0, 1);

    // 4 flags, group guid 8, sequence 4, member count 4; the other member: "Member" 7, guid 8, four bytes;
    // leader 8; loot method 1, master looter 8, threshold and two difficulties 3
    CHECK_EQ(uint32(packet.size()), 4u + 8u + 4u + 4u + (7u + 8u + 4u) + 8u + 1u + 8u + 3u);

    sCharacterCache.Clear();
}
