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

#include "support/TestHarness.h"
#include "spells/classes/druid/restoration/WildGrowth.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/hooks/AuraApplyHook.h"
#include "spells/hooks/PeriodicTickHook.h"
#include "spells/hooks/SelectTargetsHook.h"
#include "support/SpellHandlerGolden.h"

#include <utility>

/**
 * @file DruidWildGrowthTest.cpp
 * @brief Wild Growth (spells/classes/druid/restoration/WildGrowth.cpp): its rows and the fall of its ticks.
 */

TEST(DruidWildGrowth_ItHasThreeRows)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Druid::RegisterWildGrowth(registry), uint32(3));
    CHECK_EQ(registry.Count(), std::size_t(3));

    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(game.Find<SelectTargetsHook>(48438) != NULL);
    CHECK(game.Find<AuraApplyHook>(48438) != NULL);
    CHECK(game.Find<PeriodicTickHook>(48438) != NULL);
    for (uint32 key : { uint32(SelectTargetsHook::Key), uint32(AuraApplyHook::Key), uint32(PeriodicTickHook::Key) })
    {
        CHECK(SpellHandlerGolden::Holds(std::make_pair(key, 48438u)));
    }
}

TEST(DruidWildGrowth_SevenTicksFallByEvenStepsAndSumToTheFlatTicks)
{
    int32 const expected[] = { 212, 141, 70, 0, -70, -141, -212 };
    int32 sum = 0;
    for (uint32 tick = 1; tick <= 7; ++tick)
    {
        CHECK_EQ(Druid::WildGrowthOffset(531, 7, tick, 0), expected[tick - 1]);
        sum += Druid::WildGrowthOffset(531, 7, tick, 0);
    }
    CHECK_EQ(sum, int32(0));
}

TEST(DruidWildGrowth_EightTicksOfABaseOf425RunFrom595To255)
{
    CHECK_EQ(425 + Druid::WildGrowthOffset(425, 8, 1, 0), int32(595));
    CHECK_EQ(425 + Druid::WildGrowthOffset(425, 8, 8, 0), int32(255));
    int32 sum = 0;
    for (uint32 tick = 1; tick <= 8; ++tick)
    {
        sum += Druid::WildGrowthOffset(425, 8, tick, 0);
    }
    CHECK_EQ(sum, int32(0));
}

TEST(DruidWildGrowth_ASlowerFallKeepsTheFirstTickAndShortensEachStep)
{
    // tier 10's 30: the first tick stays x1.4, the last is x0.84 and not x0.6
    CHECK_EQ(Druid::WildGrowthOffset(531, 7, 1, 30), Druid::WildGrowthOffset(531, 7, 1, 0));
    CHECK_EQ(Druid::WildGrowthOffset(531, 7, 7, 30), int32(-84));
    CHECK_EQ(Druid::WildGrowthOffset(1000, 7, 7, 30), int32(-160));
    CHECK_EQ(Druid::WildGrowthOffset(1000, 7, 4, 30), int32(120));
}

TEST(DruidWildGrowth_ARefreshedDurationCountsItsLastTick)
{
    CHECK_EQ(Druid::WildGrowthTicks(7000, 1000), uint32(7));
    CHECK_EQ(Druid::WildGrowthTicks(6090, 870), uint32(7));
    // a refresh with half a tick still running
    CHECK_EQ(Druid::WildGrowthTicks(7500, 1000), uint32(8));
    CHECK_EQ(Druid::WildGrowthOffset(425, Druid::WildGrowthTicks(7500, 1000), 7, 0), int32(-121));
    CHECK_EQ(Druid::WildGrowthOffset(425, Druid::WildGrowthTicks(7500, 1000), 8, 0), int32(-170));
    CHECK_EQ(Druid::WildGrowthTicks(0, 1000), uint32(0));
    CHECK_EQ(Druid::WildGrowthTicks(7000, 0), uint32(0));
}

TEST(DruidWildGrowth_OneTickOrNoBasePartHasNoOffset)
{
    CHECK_EQ(Druid::WildGrowthOffset(531, 1, 1, 0), int32(0));
    CHECK_EQ(Druid::WildGrowthOffset(531, 0, 1, 0), int32(0));
    CHECK_EQ(Druid::WildGrowthOffset(531, 7, 0, 0), int32(0));
    CHECK_EQ(Druid::WildGrowthOffset(0, 7, 1, 0), int32(0));
    // a tick past the last counts as the last
    CHECK_EQ(Druid::WildGrowthOffset(531, 7, 9, 0), Druid::WildGrowthOffset(531, 7, 7, 0));
}
