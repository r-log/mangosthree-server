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

/// Tests of rogue/combat/CombatReadiness.cpp: its rows at the proc hook of 74001 and the removal hook of 74002, and
/// when the state has waited too long for a strike. Scenario 2883 reads the stacks and the end in game.

#include "support/TestHarness.h"
#include "support/SpellHandlerGolden.h"
#include "spells/classes/rogue/combat/CombatReadiness.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/hooks/AuraRemoveHook.h"
#include "spells/hooks/OnProcHook.h"

#include <cstddef>
#include <utility>

TEST(RogueCombatReadiness_TheFileHoldsAProcRowAndARemovalRowInTheGame)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Rogue::RegisterCombatReadiness(registry), uint32(2));
    CHECK_EQ(registry.Count(), std::size_t(2));
    CHECK(registry.Find<OnProcHook>(74001) != NULL);
    CHECK(registry.Find<AuraRemoveHook>(74002) != NULL);
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(OnProcHook::Key), uint32(74001))));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AuraRemoveHook::Key), uint32(74002))));
}

TEST(RogueCombatReadiness_TheStateRunsOutTenSecondsAfterTheCastWithNoInsight)
{
    CHECK(!Rogue::ReadinessRanOut(20000, 10001, 10000, false));      // 9999 ms gone
    CHECK(Rogue::ReadinessRanOut(20000, 10000, 10000, false));
    CHECK(Rogue::ReadinessRanOut(20000, 500, 10000, false));
    CHECK(!Rogue::ReadinessRanOut(20000, 10000, 10000, true));
}
