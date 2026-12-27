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
 * @file RogueLegendaryTest.cpp
 * @brief The legendary daggers (spells/classes/rogue/RogueLegendary.cpp): their rows and their two chances.
 */

#include "support/TestHarness.h"
#include "spells/classes/rogue/RogueLegendary.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/OnProcHook.h"
#include "support/SpellHandlerGolden.h"

#include <utility>

TEST(RogueLegendary_TheFileHoldsItsRowsInTheGameAndTheGolden)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Rogue::RegisterRogueLegendary(registry), uint32(7));
    CHECK_EQ(registry.Count(), std::size_t(7));

    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    for (uint32 spell : { 109939u, 109956u, 109960u })
    {
        CHECK(registry.Find<CheckProcHook>(spell) != NULL);
        CHECK(game.Find<CheckProcHook>(spell) == registry.Find<CheckProcHook>(spell));
        CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(CheckProcHook::Key), spell)));
        CHECK(registry.Find<OnProcHook>(spell) != NULL);
        CHECK(game.Find<OnProcHook>(spell) == registry.Find<OnProcHook>(spell));
        CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(OnProcHook::Key), spell)));
    }
    CHECK(registry.Find<OnProcHook>(109949) != NULL);
    CHECK(game.Find<OnProcHook>(109949) == registry.Find<OnProcHook>(109949));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(OnProcHook::Key), uint32(109949))));
}

TEST(RogueLegendary_TheChanceOfAHitByTree)
{
    CHECK_EQ(Rogue::DaggerChance(182), 23.5f);
    CHECK_EQ(Rogue::DaggerChance(181), 9.5f);
    CHECK_EQ(Rogue::DaggerChance(183), 27.5f);
    CHECK_EQ(Rogue::DaggerChance(0), 0.0f);
}

TEST(RogueLegendary_FuryComesAfterThirtyStacksAndIsSureAtFortyNine)
{
    CHECK_EQ(Rogue::FuryChance(0), 0.0f);
    CHECK_EQ(Rogue::FuryChance(30), 0.0f);
    CHECK_EQ(Rogue::FuryChance(31), 100.0f / 19.0f);
    CHECK_EQ(Rogue::FuryChance(40), 10.0f);
    CHECK_EQ(Rogue::FuryChance(49), 100.0f);
    CHECK_EQ(Rogue::FuryChance(50), 100.0f);
}
