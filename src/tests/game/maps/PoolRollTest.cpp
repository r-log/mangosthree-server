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
 * @file PoolRollTest.cpp
 * @brief Which member of a pool comes up: a free one, by its chance.
 */

#include "support/TestHarness.h"
#include "maps/PoolRoll.h"

#include <set>

namespace
{
    PoolObjectList Members(uint32 count, float chance = 0.0f)
    {
        PoolObjectList list;
        for (uint32 i = 1; i <= count; ++i)
        {
            list.push_back(PoolObject(i, chance));
        }
        return list;
    }

    uint32 Rolled(PoolObjectList const& explicitly, PoolObjectList const& equal, std::set<uint32> const& up,
                  float explicitRoll, float equalRoll)
    {
        PoolObject const* member = RollPoolMember(explicitly, equal,
                                                  [&up](PoolObject const& m) { return !up.count(m.guid); },
                                                  explicitRoll, equalRoll);
        return member ? member->guid : 0;
    }
}

TEST(PoolRollFillsAPoolOfFourHundredWithOneHundredAndTen)
{
    PoolObjectList const members = Members(400);
    std::set<uint32> up;
    for (uint32 i = 0; i < 110; ++i)
    {
        uint32 const rolled = Rolled(PoolObjectList(), members, up, 0.0f, (i * 37 % 100) / 100.0f);
        REQUIRE(rolled != 0);
        up.insert(rolled);
    }
    CHECK_EQ(up.size(), size_t(110));
}

TEST(PoolRollTakesTheOnlyFreeMember)
{
    CHECK_EQ(Rolled(PoolObjectList(), Members(4), { 1, 2, 4 }, 0.0f, 0.0f), 3u);
    CHECK_EQ(Rolled(PoolObjectList(), Members(4), { 1, 2, 4 }, 0.0f, 0.999f), 3u);
    CHECK_EQ(Rolled(PoolObjectList(), Members(4), { 1, 2, 3, 4 }, 0.0f, 0.5f), 0u);
}

TEST(PoolRollWeighsTheFreeMembersByTheirChances)
{
    PoolObjectList members = Members(3, 45.0f);
    members[2].chance = 10.0f;
    // with the first one up, 45 and 10 of 55 are left
    CHECK_EQ(Rolled(PoolObjectList(), members, { 1 }, 0.0f, 0.80f), 2u);
    CHECK_EQ(Rolled(PoolObjectList(), members, { 1 }, 0.0f, 0.83f), 3u);
}

TEST(PoolRollLetsMembersWithoutAChanceShareTheRest)
{
    PoolObjectList members = Members(3);
    members[0].chance = 20.0f;                              // the two others weigh 40 each
    CHECK_EQ(Rolled(PoolObjectList(), members, {}, 0.0f, 0.19f), 1u);
    CHECK_EQ(Rolled(PoolObjectList(), members, {}, 0.0f, 0.21f), 2u);
    CHECK_EQ(Rolled(PoolObjectList(), members, {}, 0.0f, 0.61f), 3u);
}

TEST(PoolRollKeepsAChanceSumBelowOneHundred)
{
    PoolObjectList explicitly = Members(2, 30.0f);
    CHECK_EQ(Rolled(explicitly, PoolObjectList(), {}, 10.0f, 0.0f), 1u);
    CHECK_EQ(Rolled(explicitly, PoolObjectList(), {}, 45.0f, 0.0f), 2u);
    CHECK_EQ(Rolled(explicitly, PoolObjectList(), {}, 75.0f, 0.0f), 0u);
    PoolObjectList equal;
    equal.push_back(PoolObject(9, 0.0f));
    CHECK_EQ(Rolled(explicitly, equal, {}, 75.0f, 0.0f), 9u);
}
