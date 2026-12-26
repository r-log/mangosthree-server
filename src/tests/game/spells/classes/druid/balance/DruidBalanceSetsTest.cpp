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
#include "spells/classes/druid/balance/BalanceSets.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/hooks/OnProcHook.h"
#include "support/SpellHandlerGolden.h"

#include <utility>

/**
 * @file DruidBalanceSetsTest.cpp
 * @brief The tier 10 Balance bonus (spells/classes/druid/balance/BalanceSets.cpp): the row and the tick.
 */

TEST(DruidBalanceSets_RegistersItsRow)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Druid::RegisterBalanceSets(registry), uint32(1));
    CHECK_EQ(registry.Count(), std::size_t(1));
    CHECK(registry.Find<OnProcHook>(70723) != NULL);
    CHECK(SpellHandlerRegistry::Game().Find<OnProcHook>(70723) != NULL);
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(OnProcHook::Key), uint32(70723))));
}

TEST(DruidBalanceSets_LanguishSplitsThePercentOfTheDamageOverItsTicks)
{
    CHECK_EQ(Druid::LanguishTick(10000, 7, 2), 350);
    CHECK_EQ(Druid::LanguishTick(999, 7, 2), 34);
    CHECK_EQ(Druid::LanguishTick(10000, 7, 0), 0);
    CHECK_EQ(Druid::LanguishTick(10000, 0, 2), 0);
}
