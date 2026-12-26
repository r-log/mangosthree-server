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
#include "spells/classes/druid/balance/NaturesGrace.h"
#include "spells/data/tables/StackingTables.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/HookKeys.h"
#include "support/SpellHandlerGolden.h"

#include <utility>

/**
 * @file DruidNaturesGraceTest.cpp
 * @brief Nature's Grace (spells/classes/druid/balance/NaturesGrace.cpp): the spells that start it and the rows.
 */

TEST(DruidNaturesGrace_MoonfireSunfireInsectSwarmAndRegrowthStartIt)
{
    for (uint32 spell : { 8921u, 93402u, 5570u, 8936u })
    {
        CHECK(Druid::FeedsNaturesGrace(spell));
    }
    for (uint32 spell : { 2912u, 5176u, 78674u, 16886u })
    {
        CHECK(!Druid::FeedsNaturesGrace(spell));
    }
}

TEST(DruidNaturesGrace_TheRowsAreTheThreeRanks)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Druid::RegisterNaturesGrace(registry), uint32(3));
    CHECK_EQ(registry.Count(), std::size_t(3));
    for (uint32 rank : { 16880u, 61345u, 61346u })
    {
        CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(CheckProcHook::Key), rank)));
        CHECK(registry.Find<CheckProcHook>(rank) != NULL);
    }
}

TEST(DruidNaturesGrace_TheBuffStandsBesideItsMarker)
{
    CHECK(Spells::StandsBesideIconMates(16886));
}
