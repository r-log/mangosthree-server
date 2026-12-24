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

/// Tests of deathknight/blood/Strangulate.cpp: the hit row and the apply row it registers on Strangulate (in the game's
/// table and the golden too) and the time the glyph adds. The bodies need a casting unit and a silence holder on a
/// map: the death knight's Strangulate scenario judges them.

#include "support/TestHarness.h"
#include "support/SpellHandlerGolden.h"
#include "spells/classes/deathknight/blood/Strangulate.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/hooks/AuraApplyHook.h"
#include "spells/hooks/PreHitHook.h"

#include <cstddef>
#include <utility>

TEST(DeathKnightStrangulate_TheFileHoldsAHitRowAndAnApplyRowInTheGame)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(DeathKnight::RegisterStrangulate(registry), uint32(2));
    CHECK_EQ(registry.Count(), std::size_t(2));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(game.Find<PreHitHook>(47476) == registry.Find<PreHitHook>(47476));
    CHECK(game.Find<AuraApplyHook>(47476) == registry.Find<AuraApplyHook>(47476));
    CHECK(registry.Find<PreHitHook>(47476) != NULL);
    CHECK(registry.Find<AuraApplyHook>(47476) != NULL);
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(PreHitHook::Key), uint32(47476))));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AuraApplyHook::Key), uint32(47476))));
    CHECK_EQ(DeathKnight::STRANGULATE_INTERRUPT, uint32(32747));
    CHECK_EQ(DeathKnight::GLYPH_OF_STRANGULATE, uint32(58618));
}

TEST(DeathKnightStrangulate_TheGlyphsTimeShrinksWithTheSilence)
{
    CHECK_EQ(DeathKnight::StrangulateExtraMs(2000, 5000, 5000), int32(2000));
    CHECK_EQ(DeathKnight::StrangulateExtraMs(2000, 2500, 5000), int32(1000));
    CHECK_EQ(DeathKnight::StrangulateExtraMs(2000, 1250, 5000), int32(500));
    CHECK_EQ(DeathKnight::StrangulateExtraMs(2000, 5000, 0), int32(0));
}
