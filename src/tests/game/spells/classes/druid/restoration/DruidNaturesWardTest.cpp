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
#include "spells/classes/druid/restoration/NaturesWard.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/DamageTakenHook.h"
#include "support/SpellHandlerGolden.h"

#include <utility>

/**
 * @file DruidNaturesWardTest.cpp
 * @brief Nature's Ward (spells/classes/druid/restoration/NaturesWard.cpp): the health that calls it and the rows.
 */

TEST(DruidNaturesWard_CallsAtOrBelowTheShare)
{
    CHECK(Druid::WardCalls(600, 1000, 100, 50));
    CHECK(Druid::WardCalls(1000, 1000, 550, 50));
    CHECK(!Druid::WardCalls(1000, 1000, 499, 50));
    // from below half to lower
    CHECK(Druid::WardCalls(400, 1000, 1, 50));
    // a lethal blow
    CHECK(!Druid::WardCalls(400, 1000, 400, 50));
    CHECK(!Druid::WardCalls(400, 1000, 900, 50));
    CHECK(!Druid::WardCalls(400, 1000, 1, 0));
    // the products pass 32 bits
    CHECK(Druid::WardCalls(3000000000u, 4000000000u, 1000000000u, 50));
    CHECK(!Druid::WardCalls(3000000000u, 4000000000u, 999999999u, 50));
}

TEST(DruidNaturesWard_RegistersItsRows)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Druid::RegisterNaturesWard(registry), uint32(4));
    CHECK_EQ(registry.Count(), std::size_t(4));

    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(registry.Find<CheckProcHook>(33881) != NULL);
    CHECK(game.Find<CheckProcHook>(33881) != NULL);
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(CheckProcHook::Key), uint32(33881))));
    CHECK(registry.Find<CheckProcHook>(33882) != NULL);
    CHECK(game.Find<CheckProcHook>(33882) != NULL);
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(CheckProcHook::Key), uint32(33882))));
    CHECK(registry.Find<DamageTakenHook>(33881) != NULL);
    CHECK(game.Find<DamageTakenHook>(33881) != NULL);
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(DamageTakenHook::Key), uint32(33881))));
    CHECK(registry.Find<DamageTakenHook>(33882) != NULL);
    CHECK(game.Find<DamageTakenHook>(33882) != NULL);
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(DamageTakenHook::Key), uint32(33882))));
}
