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
#include "spells/classes/druid/restoration/RestorationSets.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/hooks/AfterCastHook.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/OnProcHook.h"
#include "support/SpellHandlerGolden.h"

#include <utility>

/**
 * @file DruidRestorationSetsTest.cpp
 * @brief The Restoration sets' mana bonuses (spells/classes/druid/restoration/RestorationSets.cpp): the rows and the
 * share of base mana.
 */

TEST(DruidRestorationSets_RegistersItsRows)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Druid::RegisterRestorationSets(registry), uint32(4));
    CHECK_EQ(registry.Count(), std::size_t(4));

    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(registry.Find<CheckProcHook>(99013) != NULL);
    CHECK(game.Find<CheckProcHook>(99013) != NULL);
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(CheckProcHook::Key), uint32(99013))));
    CHECK(registry.Find<OnProcHook>(99013) != NULL);
    CHECK(game.Find<OnProcHook>(99013) != NULL);
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(OnProcHook::Key), uint32(99013))));
    CHECK(registry.Find<CheckProcHook>(105715) != NULL);
    CHECK(game.Find<CheckProcHook>(105715) != NULL);
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(CheckProcHook::Key), uint32(105715))));
    CHECK(registry.Find<AfterCastHook>(29166) != NULL);
    CHECK(game.Find<AfterCastHook>(29166) != NULL);
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AfterCastHook::Key), uint32(29166))));
}

TEST(DruidRestorationSets_AShareOfBaseManaIsCutToAWholeNumber)
{
    CHECK_EQ(Druid::BaseManaShare(10050, 1), int32(100));
    CHECK_EQ(Druid::BaseManaShare(10050, 0), int32(0));
    CHECK_EQ(Druid::BaseManaShare(10050, -1), int32(0));
}
