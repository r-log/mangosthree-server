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
#include "spells/classes/druid/restoration/Revitalize.h"
#include "spells/data/SpellMgr.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/hooks/AfterCastHook.h"
#include "spells/hooks/CheckProcHook.h"
#include "support/SpellHandlerGolden.h"

#include <utility>

/**
 * @file DruidRevitalizeTest.cpp
 * @brief Revitalize (spells/classes/druid/restoration/Revitalize.cpp): the rows and the heal tick test.
 */

TEST(DruidRevitalize_RegistersItsRows)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Druid::RegisterRevitalize(registry), uint32(4));
    CHECK_EQ(registry.Count(), std::size_t(4));

    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(registry.Find<CheckProcHook>(48539) != NULL);
    CHECK(game.Find<CheckProcHook>(48539) != NULL);
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(CheckProcHook::Key), uint32(48539))));
    CHECK(registry.Find<CheckProcHook>(48544) != NULL);
    CHECK(game.Find<CheckProcHook>(48544) != NULL);
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(CheckProcHook::Key), uint32(48544))));
    CHECK(registry.Find<AfterCastHook>(33763) != NULL);
    CHECK(game.Find<AfterCastHook>(33763) != NULL);
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AfterCastHook::Key), uint32(33763))));
    CHECK(registry.Find<AfterCastHook>(94447) != NULL);
    CHECK(game.Find<AfterCastHook>(94447) != NULL);
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AfterCastHook::Key), uint32(94447))));
}

TEST(DruidRevitalize_AHealTickOfANamedSpellCounts)
{
    uint32 const tick = PROC_EX_PERIODIC_POSITIVE | PROC_EX_NORMAL_HIT;
    CHECK(Druid::TickOf(774, tick, { 774, 33763 }));
    CHECK(Druid::TickOf(33763, PROC_EX_PERIODIC_POSITIVE | PROC_EX_CRITICAL_HIT, { 774, 33763 }));
    CHECK(!Druid::TickOf(774, PROC_EX_NORMAL_HIT, { 774, 33763 }));     // a direct heal
    CHECK(!Druid::TickOf(8936, tick, { 774, 33763 }));                   // another spell
    CHECK(!Druid::TickOf(0, tick, { 774, 33763 }));                      // no spell
}
