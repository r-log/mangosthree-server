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
 * @file DruidInnervateTest.cpp
 * @brief Innervate (spells/classes/druid/balance/Innervate.cpp): its rows and its leaf.
 */

#include "support/TestHarness.h"
#include "spells/classes/druid/balance/Innervate.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/hooks/AuraAmountHook.h"
#include "spells/hooks/AuraApplyHook.h"
#include "support/SpellHandlerGolden.h"

#include <utility>

TEST(DruidInnervate_TheFileHoldsItsRowsInTheGameAndTheGolden)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Druid::RegisterInnervate(registry), uint32(2));
    CHECK_EQ(registry.Count(), std::size_t(2));

    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(registry.Find<AuraAmountHook>(29166) != NULL);
    CHECK(game.Find<AuraAmountHook>(29166) == registry.Find<AuraAmountHook>(29166));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AuraAmountHook::Key), uint32(29166))));
    CHECK(registry.Find<AuraApplyHook>(29166) != NULL);
    CHECK(game.Find<AuraApplyHook>(29166) == registry.Find<AuraApplyHook>(29166));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AuraApplyHook::Key), uint32(29166))));
}

TEST(DruidInnervate_ATickIsThePercentOfTheMaximumOverTheTicksAQuarterForAnother)
{
    CHECK_EQ(Druid::InnervateTick(20000, 20, true, 10), 400);
    CHECK_EQ(Druid::InnervateTick(20000, 20, false, 10), 100);
    CHECK_EQ(Druid::InnervateTick(0, 20, true, 10), 0);
    CHECK_EQ(Druid::InnervateTick(20000, 0, true, 10), 0);
    CHECK_EQ(Druid::InnervateTick(20000, -20, true, 10), 0);
    CHECK_EQ(Druid::InnervateTick(20000, 20, true, 0), 0);
}
