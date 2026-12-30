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
 * @file GatheringActivityTest.cpp
 * @brief The gatherers' rule: the shortened delay, and who counts as gathering steadily.
 */

#include "support/TestHarness.h"
#include "maps/GatheringActivity.h"

namespace
{
    GatheringActivity::Rule const kRule = { 900, 3, 300, 2, 60 };
    uint32 const kZone = 215;
    uint32 const kMiningSkill = 186;
    uint32 const kHerbs = 182;

    uint32 Steady(GatheringActivity const& activity, time_t now, uint32 skill = kMiningSkill)
    {
        return activity.CountSteady(kZone, skill, now, kRule, [](uint64) { return true; });
    }

    void Picks(GatheringActivity& activity, uint64 player, time_t a, time_t b, time_t c)
    {
        activity.AddPick(player, kZone, kMiningSkill, a, kRule);
        activity.AddPick(player, kZone, kMiningSkill, b, kRule);
        activity.AddPick(player, kZone, kMiningSkill, c, kRule);
    }
}

TEST(GatheringDelayShortensFromThreePlayers)
{
    CHECK_EQ(GatheringActivity::RespawnDelay(600, 0, kRule), 600u);
    CHECK_EQ(GatheringActivity::RespawnDelay(600, 2, kRule), 600u);
    CHECK_EQ(GatheringActivity::RespawnDelay(600, 3, kRule), 400u);
    CHECK_EQ(GatheringActivity::RespawnDelay(600, 5, kRule), 240u);
    CHECK_EQ(GatheringActivity::RespawnDelay(600, 20, kRule), 60u);
    CHECK_EQ(GatheringActivity::RespawnDelay(600, 100, kRule), 60u);
    CHECK_EQ(GatheringActivity::RespawnDelay(30, 10, kRule), 30u);   // never over the node's own
}

TEST(GatheringCountsAfterThreePicksOverFiveMinutes)
{
    GatheringActivity activity;
    activity.AddPick(1, kZone, kMiningSkill, 1000, kRule);
    activity.AddPick(1, kZone, kMiningSkill, 1100, kRule);
    CHECK_EQ(Steady(activity, 1400), 0u);                   // two picks
    activity.AddPick(1, kZone, kMiningSkill, 1200, kRule);
    CHECK_EQ(Steady(activity, 1299), 0u);                   // the first is not five minutes old
    CHECK_EQ(Steady(activity, 1300), 1u);
    CHECK_EQ(Steady(activity, 1900), 1u);
    CHECK_EQ(Steady(activity, 1901), 0u);                   // the first left the window
    CHECK_EQ(Steady(activity, 1300, kHerbs), 0u);           // herbs apart
}

TEST(GatheringDropsWhoIsNotThereAndTakesHimBack)
{
    GatheringActivity activity;
    Picks(activity, 1, 1000, 1010, 1020);
    Picks(activity, 2, 1000, 1010, 1020);
    CHECK_EQ(Steady(activity, 1300), 2u);
    CHECK_EQ(activity.CountSteady(kZone, kMiningSkill, 1300, kRule, [](uint64 p) { return p != 2; }), 1u);
    CHECK_EQ(Steady(activity, 1300), 2u);
}

TEST(GatheringForgetsOldPicks)
{
    GatheringActivity activity;
    Picks(activity, 1, 1000, 1010, 1020);
    for (uint32 i = 0; i < 1000; ++i)
    {
        activity.AddPick(2, kZone, kMiningSkill, 3000, kRule);
    }
    CHECK_EQ(activity.Size(), size_t(1));                   // player 1 is gone, player 2 is held once
}
