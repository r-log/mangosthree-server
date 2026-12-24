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

/// Tests of deathknight/blood/DeathPact.cpp: the cast check and target rows in the game's table and the golden. The
/// minion needs a map: a scenario of the death knight's campaign judges the refusal, the kill and the heal.

#include "support/TestHarness.h"
#include "support/SpellHandlerGolden.h"
#include "spells/classes/deathknight/blood/DeathPact.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/hooks/CheckCastHook.h"
#include "spells/hooks/SelectTargetsHook.h"

#include <cstddef>
#include <utility>

TEST(DeathKnightDeathPact_TheFileHoldsItsTwoRowsInTheGame)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(DeathKnight::RegisterDeathPact(registry), uint32(2));
    CHECK_EQ(registry.Count(), std::size_t(2));
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(registry.Find<CheckCastHook>(48743) != NULL);
    CHECK(game.Find<CheckCastHook>(48743) == registry.Find<CheckCastHook>(48743));
    CHECK(game.Find<SelectTargetsHook>(48743) == registry.Find<SelectTargetsHook>(48743));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(CheckCastHook::Key), uint32(48743))));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(SelectTargetsHook::Key), uint32(48743))));
    CHECK_EQ(DeathKnight::DEATH_PACT, uint32(48743));
}
