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

/// Tests of hunter/pets/BasicAttacks.cpp: its rows and Wild Hunt's two rules. The casts need a map: the hunter pet
/// scenarios judge them.

#include "support/TestHarness.h"
#include "support/SpellHandlerGolden.h"
#include "spells/classes/hunter/pets/BasicAttacks.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/hooks/AfterCastHook.h"
#include "spells/hooks/DamageDoneHook.h"
#include "spells/hooks/EffectValueHook.h"
#include "spells/hooks/PowerCostHook.h"

#include <cstddef>
#include <utility>

TEST(HunterBasicAttacks_TheFileHoldsFourRowsForEachAttack)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Hunter::RegisterBasicAttacks(registry), uint32(12));
    CHECK_EQ(registry.Count(), std::size_t(12));
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    for (uint32 spellId : { 16827u, 17253u, 49966u })
    {
        CHECK(game.Find<EffectValueHook>(spellId) == registry.Find<EffectValueHook>(spellId));
        CHECK(game.Find<PowerCostHook>(spellId) == registry.Find<PowerCostHook>(spellId));
        CHECK(game.Find<DamageDoneHook>(spellId) == registry.Find<DamageDoneHook>(spellId));
        CHECK(game.Find<AfterCastHook>(spellId) == registry.Find<AfterCastHook>(spellId));
        CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AfterCastHook::Key), spellId)));
        CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(EffectValueHook::Key), spellId)));
        CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(PowerCostHook::Key), spellId)));
        CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(DamageDoneHook::Key), spellId)));
    }
}

TEST(HunterBasicAttacks_WildHuntWorksFromFiftyFocus)
{
    CHECK_EQ(Hunter::WildHuntPercent(49, 120), int32(0));
    CHECK_EQ(Hunter::WildHuntPercent(50, 120), int32(120));
    CHECK_EQ(Hunter::WildHuntPercent(100, 60), int32(60));

    CHECK_EQ(Hunter::WildHuntCost(25, 25, 49, 100), uint32(25));
    CHECK_EQ(Hunter::WildHuntCost(25, 25, 50, 100), uint32(50));
    CHECK_EQ(Hunter::WildHuntCost(25, 25, 100, 100), uint32(50));
    CHECK_EQ(Hunter::WildHuntCost(25, 25, 100, 50), uint32(38));
    CHECK_EQ(Hunter::WildHuntCost(0, 25, 100, 100), uint32(25));   // a free attack pays Wild Hunt's part
    CHECK_EQ(Hunter::WildHuntCost(12, 25, 100, 100), uint32(37));  // half price
    CHECK_EQ(Hunter::WildHuntCost(25, 25, 100, 0), uint32(25));
}
