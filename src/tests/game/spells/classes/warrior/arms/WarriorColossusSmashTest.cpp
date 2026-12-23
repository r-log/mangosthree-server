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

/// Tests of warrior/arms/ColossusSmash.cpp: the one row it registers at the after-hit hook of Colossus Smash (86346), in
/// the game's table too, and the ids it names (Glyph of Colossus Smash 89003, Sunder Armor 58567). Scenario 1846 records
/// the armor Smash takes off and the glyph's stack.

#include "support/TestHarness.h"
#include "support/SpellHandlerGolden.h"
#include "game/spells/classes/warrior/WarriorTestHelpers.h"
#include "spells/classes/warrior/arms/ColossusSmash.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/hooks/AfterHitHook.h"

#include <cstddef>
#include <utility>

TEST(WarriorColossusSmash_TheFileHoldsOneAfterHitRowForSmashInTheGame)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Warrior::RegisterColossusSmash(registry), uint32(1));
    CHECK_EQ(registry.Count(), std::size_t(1));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(AfterHitHook::Key), std::size_t(1));
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(registry.Find<AfterHitHook>(Warrior::COLOSSUS_SMASH) != NULL);
    CHECK(game.Find<AfterHitHook>(Warrior::COLOSSUS_SMASH) == registry.Find<AfterHitHook>(Warrior::COLOSSUS_SMASH));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AfterHitHook::Key), Warrior::COLOSSUS_SMASH)));
    CHECK_EQ(Warrior::COLOSSUS_SMASH, uint32(86346));
    CHECK_EQ(Warrior::GLYPH_OF_COLOSSUS_SMASH, uint32(89003));
    CHECK_EQ(Warrior::SUNDER_ARMOR_EFFECT, uint32(58567));

    // the glyph's Sunder Armor is not a row of this file
    CHECK(registry.Find<AfterHitHook>(Warrior::SUNDER_ARMOR_EFFECT) == NULL);
}
