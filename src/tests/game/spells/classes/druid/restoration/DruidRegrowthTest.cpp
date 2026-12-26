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
#include "spells/classes/druid/restoration/Regrowth.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/hooks/PeriodicTickHook.h"
#include "support/SpellHandlerGolden.h"

#include <utility>

/**
 * @file DruidRegrowthTest.cpp
 * @brief Glyph of Regrowth (spells/classes/druid/restoration/Regrowth.cpp): the health that refreshes and the row.
 */

TEST(DruidRegrowth_RefreshesAtOrBelowTheShare)
{
    CHECK(Druid::RegrowthRefreshes(500, 1000, 50));
    CHECK(Druid::RegrowthRefreshes(1, 1000, 50));
    CHECK(!Druid::RegrowthRefreshes(501, 1000, 50));
    CHECK(!Druid::RegrowthRefreshes(500, 1000, 0));
    // the products pass 32 bits
    CHECK(Druid::RegrowthRefreshes(2000000000u, 4000000000u, 50));
    CHECK(!Druid::RegrowthRefreshes(2000000001u, 4000000000u, 50));
}

TEST(DruidRegrowth_RegistersItsRow)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Druid::RegisterRegrowth(registry), uint32(1));
    CHECK_EQ(registry.Count(), std::size_t(1));

    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(registry.Find<PeriodicTickHook>(8936) != NULL);
    CHECK(game.Find<PeriodicTickHook>(8936) != NULL);
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(PeriodicTickHook::Key), uint32(8936))));
}
