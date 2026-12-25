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

/// Tests of deathknight/frost/ChillOfTheGrave.cpp: the rows it registers, in the game's table and the golden too.
/// Its bodies need a map and client spells; the scenario 2294 judges them.

#include "support/TestHarness.h"
#include "support/SpellHandlerGolden.h"
#include "spells/classes/deathknight/frost/ChillOfTheGrave.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/hooks/AfterCastHook.h"
#include "spells/hooks/CheckProcHook.h"

#include <cstddef>
#include <utility>

TEST(DeathKnightChillOfTheGrave_TheFileHoldsItsRowsInTheGame)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(DeathKnight::RegisterChillOfTheGrave(registry), uint32(6));
    CHECK_EQ(registry.Count(), std::size_t(6));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    for (uint32 talent : { 49149u, 50115u })
    {
        CHECK(registry.Find<CheckProcHook>(talent) != NULL);
        CHECK(game.Find<CheckProcHook>(talent) == registry.Find<CheckProcHook>(talent));
        CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(CheckProcHook::Key), talent)));
    }
    for (uint32 spell : { 45477u, 45524u, 49020u, 49184u })
    {
        CHECK(registry.Find<AfterCastHook>(spell) != NULL);
        CHECK(game.Find<AfterCastHook>(spell) == registry.Find<AfterCastHook>(spell));
        CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AfterCastHook::Key), spell)));
    }
    CHECK(registry.Find<AfterCastHook>(45462) == NULL);
}
