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
#include "spells/classes/hunter/marksmanship/MarkedForDeath.h"
#include "spells/data/tables/StackingTables.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/hooks/AfterHitHook.h"
#include "support/SpellHandlerGolden.h"

#include <utility>

/**
 * @file HunterMarkedForDeathTest.cpp
 * @brief Marked for Death (spells/classes/hunter/marksmanship/MarkedForDeath.cpp): its rows, and the two marks of one
 * icon.
 */

TEST(HunterMarkedForDeath_BothShotsHaveTheirRow)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Hunter::RegisterMarkedForDeath(registry), uint32(2));
    CHECK_EQ(registry.Count(), std::size_t(2));

    for (uint32 shot : { 3044u, 53209u })
    {
        CHECK(SpellHandlerRegistry::Game().Find<AfterHitHook>(shot) != NULL);
        CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AfterHitHook::Key), shot)));
    }
}

TEST(HunterMarkedForDeath_ItsMarkStandsBesideHuntersMark)
{
    CHECK(Spells::StandsBesideIconMates(1130));
    CHECK(Spells::StandsBesideIconMates(88691));
}
