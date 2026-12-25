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

/// Tests of deathknight/frost/HungeringCold.cpp: the rows it registers, in the game's table and the golden
/// too, and which events may end the freeze.

#include "support/TestHarness.h"
#include "support/SpellHandlerGolden.h"
#include "spells/classes/deathknight/frost/HungeringCold.h"
#include "data/dbc/SharedDefines.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/PreHitHook.h"

#include <cstddef>
#include <utility>

TEST(DeathKnightHungeringCold_TheFileHoldsItsRowsInTheGame)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(DeathKnight::RegisterHungeringCold(registry), uint32(2));
    CHECK_EQ(registry.Count(), std::size_t(2));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(registry.Find<PreHitHook>(49203) != NULL);
    CHECK(game.Find<PreHitHook>(49203) == registry.Find<PreHitHook>(49203));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(PreHitHook::Key), uint32(49203))));
    CHECK(registry.Find<CheckProcHook>(49203) != NULL);
    CHECK(game.Find<CheckProcHook>(49203) == registry.Find<CheckProcHook>(49203));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(CheckProcHook::Key), uint32(49203))));
}

TEST(DeathKnightHungeringCold_EverythingButADiseaseEndsTheFreeze)
{
    CHECK(!DeathKnight::HungeringColdThaws(DISPEL_DISEASE));
    CHECK(DeathKnight::HungeringColdThaws(DISPEL_MAGIC));     // a shadow bolt
    CHECK(DeathKnight::HungeringColdThaws(DISPEL_NONE));      // no spell: a white hit
}
