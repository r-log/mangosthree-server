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
#include "spells/classes/druid/restoration/Rejuvenation.h"
#include "spells/data/tables/HealTables.h"
#include "spells/data/tables/TargetingTables.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/hooks/AuraApplyHook.h"
#include "support/SpellHandlerGolden.h"

#include <utility>

/**
 * @file DruidRejuvenationTest.cpp
 * @brief Rejuvenation's apply (spells/classes/druid/restoration/Rejuvenation.cpp): the instant part, the tables it
 * needs and the rows.
 */

TEST(DruidRejuvenation_InstantPartIsAShareOfAllTicks)
{
    CHECK_EQ(Druid::InstantPart(3308, 4, 15), int32(1984));
    CHECK_EQ(Druid::InstantPart(3308, 8, 15), int32(3969));
    CHECK_EQ(Druid::InstantPart(3308, 4, 5), int32(661));
    CHECK_EQ(Druid::InstantPart(3308, 4, 0), int32(0));
    // the product passes 32 bits
    CHECK_EQ(Druid::InstantPart(20000000, 8, 15), int32(24000000));
}

TEST(DruidRejuvenation_ACarriedRestIsOneMoreTick)
{
    CHECK_EQ(Druid::TicksIn(12000, 3000), uint32(4));
    CHECK_EQ(Druid::TicksIn(12001, 3000), uint32(5));
    CHECK_EQ(Druid::TicksIn(15000, 3000), uint32(5));
    CHECK_EQ(Druid::TicksIn(0, 3000), uint32(0));
    CHECK_EQ(Druid::TicksIn(12000, 0), uint32(0));
}

TEST(DruidRejuvenation_TimeslipDoublesTheWholeTicksOnly)
{
    CHECK_EQ(Druid::TimeslipExtra(12000, 3000), int32(12000));
    CHECK_EQ(Druid::TimeslipExtra(14999, 3000), int32(12000));
    CHECK_EQ(Druid::TimeslipExtra(6000, 2000), int32(6000));
    CHECK_EQ(Druid::TimeslipExtra(12000, 0), int32(0));
}

TEST(DruidRejuvenation_InstantHealTakesNoDoneBonus)
{
    CHECK(Spells::HealTakesNoDoneBonus(64801));
    CHECK(!Spells::HealTakesNoDoneBonus(774));
}

TEST(DruidRejuvenation_ItsTargetsAreCounted)
{
    CHECK(AuraTargetsCounted(774));
    CHECK(AuraTargetsCounted(70691));
    CHECK(!AuraTargetsCounted(8936));
    CHECK(!AuraTargetsCounted(33763));
    CHECK_EQ(AuraTargetLimit(774), uint32(0));
}

TEST(DruidRejuvenation_RegistersItsRows)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Druid::RegisterRejuvenation(registry), uint32(2));
    CHECK_EQ(registry.Count(), std::size_t(2));

    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    for (uint32 spell : { 774u, 8936u })
    {
        CHECK(registry.Find<AuraApplyHook>(spell) != NULL);
        CHECK(game.Find<AuraApplyHook>(spell) != NULL);
        CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AuraApplyHook::Key), spell)));
    }
}
