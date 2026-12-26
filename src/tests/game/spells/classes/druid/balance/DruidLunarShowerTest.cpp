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
#include "spells/classes/druid/balance/LunarShower.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/HookKeys.h"
#include "spells/hooks/LaunchHook.h"
#include "support/SpellHandlerGolden.h"

#include <utility>

/**
 * @file DruidLunarShowerTest.cpp
 * @brief Lunar Shower (spells/classes/druid/balance/LunarShower.cpp): the spells that feed it and its rows.
 */

TEST(DruidLunarShower_MoonfireAndSunfireFeedIt)
{
    CHECK(Druid::FeedsLunarShower(8921));
    CHECK(Druid::FeedsLunarShower(93402));
    CHECK(!Druid::FeedsLunarShower(2912));
    CHECK(!Druid::FeedsLunarShower(5176));
    CHECK(!Druid::FeedsLunarShower(0));
}

TEST(DruidLunarShower_TheRowsAreTheThreeRanksAndTheTwoCasts)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Druid::RegisterLunarShower(registry), uint32(5));
    CHECK_EQ(registry.Count(), std::size_t(5));
    std::pair<uint32, uint32> const keys[] =
    {
        { CheckProcHook::Key, 33603 }, { CheckProcHook::Key, 33604 }, { CheckProcHook::Key, 33605 },
        { LaunchHook::Key, 8921 }, { LaunchHook::Key, 93402 },
    };
    for (auto const& key : keys)
    {
        CHECK(SpellHandlerGolden::Holds(key));
    }
}
