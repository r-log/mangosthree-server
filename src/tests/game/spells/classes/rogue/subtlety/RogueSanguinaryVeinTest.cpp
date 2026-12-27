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
#include "support/SpellHandlerGolden.h"
#include "spells/classes/rogue/subtlety/SanguinaryVein.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/hooks/CheckProcHook.h"

#include <cstddef>
#include <utility>

/**
 * @file RogueSanguinaryVeinTest.cpp
 * @brief Sanguinary Vein and Gouge: which damage it spares, and the one row in the game. Scenario 2935 reads it in
 * game.
 */

TEST(RogueSanguinaryVein_SparesOnlyATickOfTheGougersOwnBleed)
{
    CHECK(Rogue::SparesGouge(true, true, true));
    CHECK(!Rogue::SparesGouge(false, true, true));
    CHECK(!Rogue::SparesGouge(true, false, true));
    CHECK(!Rogue::SparesGouge(true, true, false));
    CHECK(!Rogue::SparesGouge(false, false, true));
    CHECK(!Rogue::SparesGouge(false, true, false));
    CHECK(!Rogue::SparesGouge(true, false, false));
    CHECK(!Rogue::SparesGouge(false, false, false));
}

TEST(RogueSanguinaryVein_TheFileHoldsOneCheckProcRowInTheGame)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Rogue::RegisterSanguinaryVein(registry), uint32(1));
    CHECK_EQ(registry.Count(), std::size_t(1));
    CHECK(registry.Find<CheckProcHook>(1776) != NULL);
    CHECK(SpellHandlerRegistry::Game().Find<CheckProcHook>(1776) == registry.Find<CheckProcHook>(1776));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(CheckProcHook::Key), uint32(1776))));
}
