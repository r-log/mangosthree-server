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

/// Tests of deathknight/unholy/DeathsAdvance.cpp: the rows it registers and the rune reading they ask. The floor on a
/// unit is the harness scenario's to prove.

#include "support/TestHarness.h"
#include "support/SpellHandlerGolden.h"
#include "spells/classes/deathknight/unholy/DeathsAdvance.h"
#include "spells/RuneService.h"
#include "entities/player/spells/RuneMgr.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/PeriodicTickHook.h"

#include <cstddef>
#include <utility>

TEST(DeathKnightDeathsAdvance_TheFileHoldsTheRanksAndTheFloorInTheGame)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(DeathKnight::RegisterDeathsAdvance(registry), uint32(3));
    CHECK_EQ(registry.Count(), std::size_t(3));
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    for (uint32 spellId : { 96269u, 96270u })
    {
        CHECK(registry.Find<CheckProcHook>(spellId) != NULL);
        CHECK(game.Find<CheckProcHook>(spellId) == registry.Find<CheckProcHook>(spellId));
        CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(CheckProcHook::Key), spellId)));
    }
    CHECK(registry.Find<PeriodicTickHook>(96268) != NULL);
    CHECK(game.Find<PeriodicTickHook>(96268) == registry.Find<PeriodicTickHook>(96268));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(PeriodicTickHook::Key), uint32(96268))));
}

TEST(DeathKnightDeathsAdvance_BothPlacesOfABaseTypeMustBeOnCooldown)
{
    RuneMgr runes;
    runes.Init(CLASS_DEATH_KNIGHT, [](uint32, float) {});

    CHECK(!Runes::PlacesOnCooldown(runes, RUNE_UNHOLY));
    runes.SetRuneCooldown(2, 5000);
    CHECK(!Runes::PlacesOnCooldown(runes, RUNE_UNHOLY));        // slot 3 is still ready
    runes.SetRuneCooldown(3, 5000);
    CHECK(Runes::PlacesOnCooldown(runes, RUNE_UNHOLY));
    CHECK(!Runes::PlacesOnCooldown(runes, RUNE_BLOOD));

    // the base type counts, whatever stands in the place now
    runes.SetCurrentRune(2, RUNE_DEATH);
    runes.SetCurrentRune(3, RUNE_DEATH);
    CHECK(Runes::PlacesOnCooldown(runes, RUNE_UNHOLY));
    runes.SetCurrentRune(0, RUNE_UNHOLY);                       // a ready unholy rune in a blood place
    CHECK(Runes::PlacesOnCooldown(runes, RUNE_UNHOLY));
    runes.SetRuneCooldown(3, 0);
    CHECK(!Runes::PlacesOnCooldown(runes, RUNE_UNHOLY));
}
