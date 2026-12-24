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

/// Tests of deathknight/blood/GlyphOfDeathStrike.cpp: the done-damage rows of Death Strike
/// and its off-hand strike and the multiplier.

#include "support/TestHarness.h"
#include "support/SpellHandlerGolden.h"
#include "spells/classes/deathknight/blood/GlyphOfDeathStrike.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/hooks/DamageDoneHook.h"

#include <cstddef>
#include <utility>

TEST(DeathKnightGlyphOfDeathStrike_TheFileHoldsItsRowsInTheGame)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(DeathKnight::RegisterGlyphOfDeathStrike(registry), uint32(2));
    CHECK_EQ(registry.Count(), std::size_t(2));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(DamageDoneHook::Key), std::size_t(2));
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    for (uint32 spellId : { 49998u, 66188u })
    {
        CHECK(registry.Find<DamageDoneHook>(spellId) != NULL);
        CHECK(game.Find<DamageDoneHook>(spellId) == registry.Find<DamageDoneHook>(spellId));
        CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(DamageDoneHook::Key), spellId)));
    }
}

TEST(DeathKnightGlyphOfDeathStrike_TwoPercentForEveryFiveRunicPowerUpToForty)
{
    // tenths of a unit: 49 is under one step, 250 five steps, 1000 and 1300 the cap
    CHECK(DeathKnight::GlyphOfDeathStrikeMultiplier(0, 2, 40) == 1.0f);
    CHECK(DeathKnight::GlyphOfDeathStrikeMultiplier(49, 2, 40) == 1.0f);
    CHECK(DeathKnight::GlyphOfDeathStrikeMultiplier(250, 2, 40) == 1.1f);
    CHECK(DeathKnight::GlyphOfDeathStrikeMultiplier(1000, 2, 40) == 1.4f);
    CHECK(DeathKnight::GlyphOfDeathStrikeMultiplier(1300, 2, 40) == 1.4f);
}
