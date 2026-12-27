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

/**
 * @file RogueMurderousIntentTest.cpp
 * @brief Murderous Intent (spells/classes/rogue/assassination/MurderousIntent.cpp): its row and its health rule.
 */

#include "support/TestHarness.h"
#include "spells/classes/rogue/assassination/MurderousIntent.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/hooks/PreHitHook.h"
#include "support/SpellHandlerGolden.h"

#include <utility>

TEST(RogueMurderousIntent_TheFileHoldsItsRowInTheGameAndTheGolden)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Rogue::RegisterMurderousIntent(registry), uint32(1));
    CHECK_EQ(registry.Count(), std::size_t(1));

    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(registry.Find<PreHitHook>(53) != NULL);
    CHECK(game.Find<PreHitHook>(53) == registry.Find<PreHitHook>(53));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(PreHitHook::Key), uint32(53))));
}

TEST(RogueMurderousIntent_BelowHealthIsStrictlyBelowThePercent)
{
    CHECK(Rogue::BelowHealth(34000, 100000, 35));
    CHECK(!Rogue::BelowHealth(35000, 100000, 35));
    CHECK(!Rogue::BelowHealth(0, 0, 35));
}
