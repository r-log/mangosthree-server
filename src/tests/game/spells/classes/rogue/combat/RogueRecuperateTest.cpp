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

/// Tests of rogue/combat/Recuperate.cpp: its one row at the aura-amount hook of 73651 and the tick's share of maximum
/// health. Scenario 2882 reads the ticks in game.

#include "support/TestHarness.h"
#include "support/SpellHandlerGolden.h"
#include "spells/classes/rogue/combat/Recuperate.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/hooks/AuraAmountHook.h"

#include <cstddef>
#include <utility>

TEST(RogueRecuperate_TheFileHoldsOneAmountRowInTheGame)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Rogue::RegisterRecuperate(registry), uint32(1));
    CHECK_EQ(registry.Count(), std::size_t(1));
    CHECK(registry.Find<AuraAmountHook>(73651) != NULL);
    CHECK(SpellHandlerRegistry::Game().Find<AuraAmountHook>(73651) == registry.Find<AuraAmountHook>(73651));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AuraAmountHook::Key), uint32(73651))));
}

TEST(RogueRecuperate_ATickIsThePercentOfMaximumHealthWithTheRanksThousandths)
{
    CHECK_EQ(int32(Rogue::RecuperateTick(198300, 3, 0)), int32(5949));
    CHECK_EQ(int32(Rogue::RecuperateTick(100000, 3, 0)), int32(3000));
    CHECK_EQ(int32(Rogue::RecuperateTick(100000, 3, 500)), int32(3500));
    CHECK_EQ(int32(Rogue::RecuperateTick(100000, 3, 1000)), int32(4000));
}
