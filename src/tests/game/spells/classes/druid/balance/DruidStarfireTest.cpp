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
#include "spells/classes/druid/balance/Starfire.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/hooks/AfterHitHook.h"
#include "spells/hooks/AuraApplyHook.h"
#include "support/SpellHandlerGolden.h"

#include <utility>

/**
 * @file DruidStarfireTest.cpp
 * @brief Glyph of Starfire (spells/classes/druid/balance/Starfire.cpp): the time one hit adds and the rows.
 */

TEST(DruidStarfire_AddsTheStepUpToTheMost)
{
    CHECK_EQ(Druid::StarfireMs(0, 3, 9), 3000);
    CHECK_EQ(Druid::StarfireMs(3000, 3, 9), 3000);
    CHECK_EQ(Druid::StarfireMs(6000, 3, 9), 3000);
    CHECK_EQ(Druid::StarfireMs(9000, 3, 9), 0);
    CHECK_EQ(Druid::StarfireMs(7500, 3, 9), 1500);
    CHECK_EQ(Druid::StarfireMs(12000, 3, 9), 0);
}

TEST(DruidStarfire_RegistersItsRows)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Druid::RegisterStarfire(registry), uint32(3));
    CHECK_EQ(registry.Count(), std::size_t(3));

    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(registry.Find<AuraApplyHook>(8921) != NULL);
    CHECK(game.Find<AuraApplyHook>(8921) != NULL);
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AuraApplyHook::Key), uint32(8921))));
    CHECK(registry.Find<AuraApplyHook>(93402) != NULL);
    CHECK(game.Find<AuraApplyHook>(93402) != NULL);
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AuraApplyHook::Key), uint32(93402))));
    CHECK(registry.Find<AfterHitHook>(2912) != NULL);
    CHECK(game.Find<AfterHitHook>(2912) != NULL);
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AfterHitHook::Key), uint32(2912))));
}
