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
 * @file RogueFinisherTalentsTest.cpp
 * @brief Relentless Strikes and Serrated Blades (spells/classes/rogue/subtlety): the chance by combo points and their
 * rows.
 */

#include "support/TestHarness.h"
#include "spells/classes/rogue/subtlety/RelentlessStrikes.h"
#include "spells/classes/rogue/subtlety/SerratedBlades.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/hooks/OnProcHook.h"
#include "support/SpellHandlerGolden.h"

#include <utility>

TEST(RogueFinisherTalents_TheChanceGrowsWithEveryComboPointUpTo100)
{
    CHECK_EQ(Rogue::FinisherChance(0, 20.0f), 0.0f);
    CHECK_EQ(Rogue::FinisherChance(1, 7.0f), 7.0f);
    CHECK_EQ(Rogue::FinisherChance(1, 14.0f), 14.0f);
    CHECK_EQ(Rogue::FinisherChance(1, 20.0f), 20.0f);
    CHECK_EQ(Rogue::FinisherChance(5, 7.0f), 35.0f);
    CHECK_EQ(Rogue::FinisherChance(5, 14.0f), 70.0f);
    CHECK_EQ(Rogue::FinisherChance(5, 20.0f), 100.0f);
    CHECK_EQ(Rogue::FinisherChance(6, 20.0f), 100.0f);
}

TEST(RogueFinisherTalents_TheFilesHoldTheirRowsInTheGameAndTheGolden)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Rogue::RegisterRelentlessStrikes(registry), uint32(3));
    CHECK_EQ(Rogue::RegisterSerratedBlades(registry), uint32(2));
    CHECK_EQ(registry.Count(), std::size_t(5));

    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    for (uint32 spell : { 14179u, 58422u, 58423u, 14171u, 14172u })
    {
        CHECK(registry.Find<OnProcHook>(spell) != NULL);
        CHECK(game.Find<OnProcHook>(spell) == registry.Find<OnProcHook>(spell));
        CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(OnProcHook::Key), spell)));
    }
    CHECK(game.Find<OnProcHook>(14181) == NULL);
}
