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

#include "support/TestHarness.h"
#include "spells/classes/druid/feral/FeralSwiftness.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/hooks/AfterCastHook.h"
#include "spells/hooks/AuraApplyHook.h"
#include "spells/hooks/DummyEffectHook.h"
#include "support/SpellHandlerGolden.h"

#include <utility>

/**
 * @file DruidFeralSwiftnessTest.cpp
 * @brief Feral Swiftness's rows (spells/classes/druid/feral/FeralSwiftness.cpp): the clearing spell, Dash and the
 * Roar of Bear Form.
 */

TEST(DruidFeralSwiftness_ClearDashAndBearRoarHaveTheirRows)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Druid::RegisterFeralSwiftness(registry), uint32(3));
    CHECK_EQ(registry.Count(), std::size_t(3));

    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(registry.Find<DummyEffectHook>(97985) != NULL);
    CHECK(game.Find<DummyEffectHook>(97985) != NULL);
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(DummyEffectHook::Key), uint32(97985))));
    CHECK(registry.Find<AfterCastHook>(1850) != NULL);
    CHECK(game.Find<AfterCastHook>(1850) != NULL);
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AfterCastHook::Key), uint32(1850))));
    CHECK(registry.Find<AuraApplyHook>(77761) != NULL);
    CHECK(game.Find<AuraApplyHook>(77761) != NULL);
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AuraApplyHook::Key), uint32(77761))));
}
