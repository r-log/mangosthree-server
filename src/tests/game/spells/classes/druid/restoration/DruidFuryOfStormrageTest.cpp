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
#include "spells/classes/druid/restoration/FuryOfStormrage.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/hooks/CastStartHook.h"
#include "spells/hooks/CheckProcHook.h"
#include "support/SpellHandlerGolden.h"

#include <utility>

/**
 * @file DruidFuryOfStormrageTest.cpp
 * @brief Fury of Stormrage (spells/classes/druid/restoration/FuryOfStormrage.cpp): the rows.
 */

TEST(DruidFuryOfStormrage_RegistersItsRows)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Druid::RegisterFuryOfStormrage(registry), uint32(3));
    CHECK_EQ(registry.Count(), std::size_t(3));

    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(registry.Find<CheckProcHook>(17104) != NULL);
    CHECK(game.Find<CheckProcHook>(17104) != NULL);
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(CheckProcHook::Key), uint32(17104))));
    CHECK(registry.Find<CheckProcHook>(24943) != NULL);
    CHECK(game.Find<CheckProcHook>(24943) != NULL);
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(CheckProcHook::Key), uint32(24943))));
    CHECK(registry.Find<CastStartHook>(2912) != NULL);
    CHECK(game.Find<CastStartHook>(2912) != NULL);
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(CastStartHook::Key), uint32(2912))));
}
