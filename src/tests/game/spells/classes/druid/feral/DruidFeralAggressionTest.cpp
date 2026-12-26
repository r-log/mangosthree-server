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
#include "spells/classes/druid/feral/FeralAggression.h"
#include "spells/classes/druid/feral/SkullBash.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/hooks/AfterCastHook.h"
#include "support/SpellHandlerGolden.h"

#include <utility>

/**
 * @file DruidFeralAggressionTest.cpp
 * @brief Feral Aggression's row and stack count (spells/classes/druid/feral/FeralAggression.cpp), and the spell each
 * rank of Brutal Impact adds to Skull Bash (SkullBash.cpp).
 */

TEST(DruidFeralAggression_FaerieFireFeralHasItsRow)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Druid::RegisterFeralAggression(registry), uint32(1));
    CHECK(registry.Find<AfterCastHook>(16857) != NULL);
    CHECK(SpellHandlerRegistry::Game().Find<AfterCastHook>(16857) != NULL);
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AfterCastHook::Key), uint32(16857))));
}

TEST(DruidFeralAggression_ACastAddsItsStacksUpToThree)
{
    CHECK_EQ(Druid::FaerieFireStacks(0, 0), uint32(1));
    CHECK_EQ(Druid::FaerieFireStacks(0, 2), uint32(2));
    CHECK_EQ(Druid::FaerieFireStacks(2, 2), uint32(3));
    CHECK_EQ(Druid::FaerieFireStacks(0, 3), uint32(3));
    CHECK_EQ(Druid::FaerieFireStacks(3, 1), uint32(3));
}

TEST(DruidBrutalImpact_EachRankHasItsCostIncrease)
{
    CHECK_EQ(Druid::BrutalImpactCost(16940), uint32(82364));
    CHECK_EQ(Druid::BrutalImpactCost(16941), uint32(82365));
    CHECK_EQ(Druid::BrutalImpactCost(0), uint32(0));
}
