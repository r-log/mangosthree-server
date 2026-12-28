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

/// The group registry: a listed group is found by its id until it is removed, a group never listed
/// is not found, and the registry a guard installs is the one sGroupRegistry answers while the
/// guard lives. The groups are loaded from rows whose leader is in the character cache, as the
/// start-up load builds them.

#include "support/TestHarness.h"
#include "support/InstalledGroupRegistry.h"
#include "support/FakeDatabase.h"
#include "Database/DatabaseEnv.h"
#include "data/stores/CharacterCache.h"
#include "social/groups/Group.h"
#include "Utilities/ObjectGuid.h"
#include "data/dbc/SharedDefines.h"
#include "persistence/characters/social/GroupRepository.h"

#include <set>

namespace
{
    const uint32 kLeaderGuidLow = 4101;

    /// The leader every test group names, in the cache as an offline character.
    void CacheTheLeader()
    {
        sCharacterCache.Clear();

        CharacterCacheEntry entry;
        entry.guid        = ObjectGuid(HIGHGUID_PLAYER, kLeaderGuidLow);
        entry.accountId   = 41;
        entry.name        = "Leader";
        entry.race        = RACE_HUMAN;
        entry.playerClass = CLASS_WARRIOR;
        entry.level       = 85;
        sCharacterCache.Add(entry);
    }

    /// A group loaded from the row of id `id`; the registry the test adds it to deletes it.
    Group* LoadedGroup(uint32 id)
    {
        GroupDataRow row;
        row.groupId = id;
        row.leaderGuid = kLeaderGuidLow;
        Group* group = new Group;
        CHECK(group->LoadGroupFromDB(row));
        return group;
    }
}

TEST(GroupRegistry_AListedGroupIsFoundByItsIdUntilItIsRemoved)
{
    CacheTheLeader();
    InstalledGroupRegistry groups;
    GroupRegistry& registry = groups.registry;

    Group* first = LoadedGroup(3);
    Group* second = LoadedGroup(4);
    registry.Add(first);
    registry.Add(second);

    CHECK(registry.Find(3) == first);
    CHECK(registry.Find(4) == second);
    CHECK(registry.Find(5) == NULL);

    registry.Remove(first);

    CHECK(registry.Find(3) == NULL);
    CHECK(registry.Find(4) == second);

    delete first;
    sCharacterCache.Clear();
}

TEST(GroupRegistry_TheGuardsRegistryIsTheInstalledOneWhileTheGuardLives)
{
    InstalledGroupRegistry outer;
    {
        InstalledGroupRegistry inner;
        CHECK(&sGroupRegistry == &inner.registry);
    }
    CHECK(&sGroupRegistry == &outer.registry);
}

namespace
{
    const uint32 kMateGuidLow = 4102;

    /// The characters the sweep is told are online.
    std::set<uint32> s_online;

    bool IsOnlineInTest(ObjectGuid const& guid)
    {
        return s_online.count(guid.GetCounter()) != 0;
    }

    /// The fakes on the global character database, for the statements a disband writes.
    struct CharacterFakes
    {
        FakeConnection query;
        FakeConnection async;
        SqlResultQueue results;
        AttachedFakes attached;

        CharacterFakes() : query(CharacterDatabase), async(CharacterDatabase),
            attached(CharacterDatabase, &query, &async, &results, /*asyncWrites*/ true) { }
    };

    /// A group of the leader and one mate, of the given type, listed in the registry.
    void ListTwo(GroupRegistry& registry, uint32 id, uint8 type)
    {
        CacheTheLeader();

        CharacterCacheEntry mate;
        mate.guid        = ObjectGuid(HIGHGUID_PLAYER, kMateGuidLow);
        mate.accountId   = 42;
        mate.name        = "Mate";
        mate.race        = RACE_HUMAN;
        mate.playerClass = CLASS_PRIEST;
        mate.level       = 85;
        sCharacterCache.Add(mate);

        GroupDataRow row;
        row.groupId = id;
        row.leaderGuid = kLeaderGuidLow;
        row.groupType = type;
        Group* group = new Group;
        CHECK(group->LoadGroupFromDB(row));
        CHECK(group->LoadMemberFromDB(kLeaderGuidLow, 0, false));
        CHECK(group->LoadMemberFromDB(kMateGuidLow, 0, false));
        registry.Add(group);
    }
}

// A party as the start-up load leaves it, nobody online: kept at two minutes, gone at five.
TEST(GroupRegistry_APartyWithNobodyOnlineIsDisbandedAfterFiveMinutes)
{
    CharacterFakes db;
    InstalledGroupRegistry groups;
    GroupRegistry& registry = groups.registry;
    ListTwo(registry, 5, GROUPTYPE_NORMAL);
    s_online.clear();

    registry.Update(1000, &IsOnlineInTest);
    registry.Update(1000 + 120, &IsOnlineInTest);
    CHECK(registry.Find(5) != NULL);
    registry.Update(1000 + 299, &IsOnlineInTest);
    CHECK(registry.Find(5) != NULL);
    registry.Update(1000 + 300, &IsOnlineInTest);
    CHECK(registry.Find(5) == NULL);
    registry.Update(1000 + 360, &IsOnlineInTest);
    CHECK(registry.Find(5) == NULL);

    CharacterDatabase.ExecuteQueuedForTest();
    CHECK(!db.async.executed.empty());
}

// One member online keeps the party with everyone listed; one who returns ends the count.
TEST(GroupRegistry_AMemberOnlineKeepsThePartyAndRestartsTheCount)
{
    CharacterFakes db;
    InstalledGroupRegistry groups;
    GroupRegistry& registry = groups.registry;
    ListTwo(registry, 6, GROUPTYPE_NORMAL);

    s_online = { kMateGuidLow };
    registry.Update(1000, &IsOnlineInTest);
    registry.Update(1000 + 3600, &IsOnlineInTest);
    CHECK(registry.Find(6) != NULL);
    CHECK_EQ(registry.Find(6)->GetMembersCount(), 2u);

    s_online.clear();
    registry.Update(5000, &IsOnlineInTest);
    s_online = { kLeaderGuidLow };
    registry.Update(5000 + 120, &IsOnlineInTest);
    s_online.clear();
    registry.Update(5000 + 360, &IsOnlineInTest);
    CHECK(registry.Find(6) != NULL);
    registry.Update(5000 + 660, &IsOnlineInTest);
    CHECK(registry.Find(6) == NULL);
}

TEST(GroupRegistry_ARaidAndAFinderGroupOutlastTheGrace)
{
    InstalledGroupRegistry groups;
    GroupRegistry& registry = groups.registry;
    ListTwo(registry, 7, GROUPTYPE_RAID);
    ListTwo(registry, 8, GROUPTYPE_LFD);
    s_online.clear();

    registry.Update(1000, &IsOnlineInTest);
    registry.Update(1000 + 3600, &IsOnlineInTest);
    CHECK(registry.Find(7) != NULL);
    CHECK(registry.Find(8) != NULL);
}

TEST(Group_APartyKeepsAMemberWhoLogsOut)
{
    InstalledGroupRegistry groups;
    GroupRegistry& registry = groups.registry;
    ListTwo(registry, 9, GROUPTYPE_NORMAL);
    ListTwo(registry, 10, GROUPTYPE_RAID);
    ListTwo(registry, 11, GROUPTYPE_LFD);

    CHECK(!registry.Find(9)->LogoutRemovesMember(false, true));
    CHECK(!registry.Find(10)->LogoutRemovesMember(false, true));
    CHECK(registry.Find(11)->LogoutRemovesMember(false, true));
    CHECK(!registry.Find(11)->LogoutRemovesMember(true, true));
    CHECK(!registry.Find(11)->LogoutRemovesMember(false, false));
}

TEST(Group_TheLeadPassesToAnOnlineMemberWhenTheLeaderLogsOut)
{
    InstalledGroupRegistry groups;
    GroupRegistry& registry = groups.registry;
    ListTwo(registry, 12, GROUPTYPE_NORMAL);
    ListTwo(registry, 13, GROUPTYPE_RAID);
    ListTwo(registry, 14, GROUPTYPE_LFD);
    ObjectGuid const leader(HIGHGUID_PLAYER, kLeaderGuidLow);
    ObjectGuid const mate(HIGHGUID_PLAYER, kMateGuidLow);
    Group::LeaderFitness const online = [](ObjectGuid const&) { return 1; };
    Group::LeaderFitness const offline = [](ObjectGuid const&) { return 0; };

    CHECK(registry.Find(12)->LeaderAfterLogout(leader, online) == mate);
    CHECK(registry.Find(13)->LeaderAfterLogout(leader, online) == mate);
    // nobody else online, another member's logout, and a finder group pass nothing
    CHECK(registry.Find(12)->LeaderAfterLogout(leader, offline).IsEmpty());
    CHECK(registry.Find(12)->LeaderAfterLogout(mate, online).IsEmpty());
    CHECK(registry.Find(14)->LeaderAfterLogout(leader, online).IsEmpty());
}

TEST(Group_TheLeadGoesToTheDungeonsMembersFirstThenToAnAssistant)
{
    InstalledGroupRegistry groups;
    GroupRegistry& registry = groups.registry;
    ListTwo(registry, 15, GROUPTYPE_RAID);
    Group& raid = *registry.Find(15);
    ObjectGuid const leader(HIGHGUID_PLAYER, kLeaderGuidLow);
    uint32 const kAssistantLow = 4103;
    CharacterCacheEntry third;
    third.guid        = ObjectGuid(HIGHGUID_PLAYER, kAssistantLow);
    third.accountId   = 43;
    third.name        = "Assistant";
    third.race        = RACE_HUMAN;
    third.playerClass = CLASS_MAGE;
    third.level       = 85;
    sCharacterCache.Add(third);
    CHECK(raid.LoadMemberFromDB(kAssistantLow, 0, true));
    ObjectGuid const assistant(HIGHGUID_PLAYER, kAssistantLow);
    ObjectGuid const mate(HIGHGUID_PLAYER, kMateGuidLow);

    CHECK(raid.LeaderAfterLogout(leader, [](ObjectGuid const&) { return 1; }) == assistant);
    CHECK(raid.LeaderAfterLogout(leader, [mate](ObjectGuid const& who) { return who == mate ? 2 : 1; }) == mate);
}
