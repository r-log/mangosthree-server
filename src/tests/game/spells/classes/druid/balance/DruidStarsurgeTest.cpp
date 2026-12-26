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
#include "spells/classes/druid/balance/Starsurge.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/HookKeys.h"
#include "spells/hooks/LaunchHook.h"
#include "spells/hooks/OnProcHook.h"
#include "support/SpellHandlerGolden.h"

#include <utility>

/**
 * @file DruidStarsurgeTest.cpp
 * @brief Shooting Stars and Glyph of Starsurge (spells/classes/druid/balance/Starsurge.cpp): which Starsurge spends the
 * free cast, and the rows.
 */

TEST(DruidStarsurge_OnlyACastThatStartedAtNothingSpendsShootingStars)
{
    CHECK(Druid::SpendsShootingStars(0));
    CHECK(!Druid::SpendsShootingStars(1));
    CHECK(!Druid::SpendsShootingStars(2000));
}

TEST(DruidStarsurge_ShootingStarsComeFromHisOwnThreeDots)
{
    CHECK(Druid::StartsShootingStars(8921));
    CHECK(Druid::StartsShootingStars(93402));
    CHECK(Druid::StartsShootingStars(5570));
    CHECK(!Druid::StartsShootingStars(0));
    CHECK(!Druid::StartsShootingStars(774));
}

TEST(DruidStarsurge_TheRowsAreShootingStarsTheLaunchAndTheGlyph)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Druid::RegisterStarsurge(registry), uint32(7));
    CHECK_EQ(registry.Count(), std::size_t(7));
    std::pair<uint32, uint32> const keys[] =
    {
        { CheckProcHook::Key, 93398 }, { CheckProcHook::Key, 93399 },
        { OnProcHook::Key, 93398 }, { OnProcHook::Key, 93399 }, { LaunchHook::Key, 78674 },
        { CheckProcHook::Key, 62971 }, { OnProcHook::Key, 62971 },
    };
    for (std::pair<uint32, uint32> const& key : keys)
    {
        CHECK(SpellHandlerGolden::Holds(key));
    }
    CHECK(registry.Find<LaunchHook>(78674) != NULL);
    CHECK(registry.Find<CheckProcHook>(62971) != NULL);
}
