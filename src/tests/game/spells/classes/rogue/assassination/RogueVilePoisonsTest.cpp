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
 * @file RogueVilePoisonsTest.cpp
 * @brief Vile Poisons (spells/classes/rogue/assassination/VilePoisons.cpp): its share of a poison's chance and its row.
 */

#include "support/TestHarness.h"
#include "combat/WeaponPoison.h"
#include "spells/classes/rogue/assassination/VilePoisons.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/hooks/AfterHitHook.h"
#include "support/SpellHandlerGolden.h"

#include <cmath>
#include <utility>

TEST(RogueVilePoisons_TheShareCutsThePoisonsChance)
{
    // Instant on a 1.8 s dagger: 25.71%, a third of it 8.49, all of it at rank 3
    float const usual = Combat::EnchantChance(8.5714f, 1800, 0, 0.0f);
    CHECK(std::fabs(usual * Rogue::PoisonShare(33) - 8.49f) < 0.01f);
    CHECK(std::fabs(usual * Rogue::PoisonShare(100) - 25.71f) < 0.01f);
}

TEST(RogueVilePoisons_TheFileHoldsItsRowInTheGameAndTheGolden)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Rogue::RegisterVilePoisons(registry), uint32(1));
    CHECK_EQ(registry.Count(), std::size_t(1));

    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(registry.Find<AfterHitHook>(51723) != NULL);
    CHECK(game.Find<AfterHitHook>(51723) == registry.Find<AfterHitHook>(51723));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AfterHitHook::Key), uint32(51723))));
}
