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

/// Tests of hunter/pets/WolverineBite.cpp: its rows and the life of the mark. The casts need a map: the scenario
/// hunter-pet-wolverine-bite judges them.

#include "support/TestHarness.h"
#include "support/SpellHandlerGolden.h"
#include "spells/classes/hunter/pets/WolverineBite.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/hooks/AfterCastHook.h"
#include "spells/hooks/CheckCastHook.h"
#include "spells/hooks/CheckProcHook.h"

#include <cstddef>
#include <utility>

TEST(HunterWolverineBite_TheFileHoldsTheMarkTheCheckAndTheUse)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Hunter::RegisterWolverineBite(registry), uint32(3));
    CHECK_EQ(registry.Count(), std::size_t(3));
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(game.Find<CheckProcHook>(34666) == registry.Find<CheckProcHook>(34666));
    CHECK(game.Find<CheckCastHook>(53508) == registry.Find<CheckCastHook>(53508));
    CHECK(game.Find<AfterCastHook>(53508) == registry.Find<AfterCastHook>(53508));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(CheckProcHook::Key), 34666u)));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(CheckCastHook::Key), 53508u)));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AfterCastHook::Key), 53508u)));
}

TEST(HunterWolverineBite_AMarkHoldsTenSeconds)
{
    CHECK(!Hunter::WolverineMarkHolds(0, 0));
    CHECK(!Hunter::WolverineMarkHolds(0, 5000));
    CHECK(Hunter::WolverineMarkHolds(5000, 5000));
    CHECK(Hunter::WolverineMarkHolds(5000, 15000));
    CHECK(!Hunter::WolverineMarkHolds(5000, 15001));
    // the server's millisecond clock wraps
    CHECK(Hunter::WolverineMarkHolds(4294967000u, 500u));
}
