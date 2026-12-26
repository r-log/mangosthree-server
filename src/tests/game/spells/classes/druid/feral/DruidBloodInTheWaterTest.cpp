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
#include "spells/classes/druid/feral/BloodInTheWater.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/hooks/PreHitHook.h"
#include "support/SpellHandlerGolden.h"

#include <utility>

/**
 * @file DruidBloodInTheWaterTest.cpp
 * @brief Blood in the Water (spells/classes/druid/feral/BloodInTheWater.cpp): its leaves and its row.
 */

TEST(DruidBloodInTheWater_ChanceGoesByTheRank)
{
    CHECK_EQ(Druid::RipRenewalChance(80318), 50);
    CHECK_EQ(Druid::RipRenewalChance(80319), 100);
    CHECK_EQ(Druid::RipRenewalChance(0), 0);
    CHECK_EQ(Druid::RipRenewalChance(105725), 0);
}

TEST(DruidBloodInTheWater_ReachesAWoundedTarget)
{
    CHECK(Druid::RipRenewalReaches(25, 100, 25));
    CHECK(!Druid::RipRenewalReaches(26, 100, 25));
    CHECK(Druid::RipRenewalReaches(60, 100, 60));
    CHECK(!Druid::RipRenewalReaches(61, 100, 60));
    CHECK(!Druid::RipRenewalReaches(0, 0, 25));
}

TEST(DruidBloodInTheWater_HasItsRows)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Druid::RegisterBloodInTheWater(registry), uint32(1));
    CHECK_EQ(registry.Count(), std::size_t(1));

    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(registry.Find<PreHitHook>(22568) != NULL);
    CHECK(game.Find<PreHitHook>(22568) != NULL);
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(PreHitHook::Key), uint32(22568))));
}
