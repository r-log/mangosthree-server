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
#include "spells/ActionBarOverride.h"
#include "spells/classes/druid/restoration/TreeOfLife.h"
#include "spells/data/tables/StackingTables.h"
#include "spells/data/tables/TargetingTables.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/hooks/AuraApplyHook.h"
#include "support/SpellHandlerGolden.h"

#include <utility>

/**
 * @file DruidTreeOfLifeTest.cpp
 * @brief Tree of Life (spells/classes/druid/restoration/TreeOfLife.cpp): its rows, the stacks that move between the two
 * Lifeblooms, the one limit and slot they share and the passive that swaps the cast.
 */

TEST(DruidTreeOfLife_BothLifebloomsHaveTheAuraApplyRow)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Druid::RegisterTreeOfLife(registry), uint32(2));
    CHECK_EQ(registry.Count(), std::size_t(2));

    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    for (uint32 spell : { 33763u, 94447u })
    {
        CHECK(registry.Find<AuraApplyHook>(spell) != NULL);
        CHECK(game.Find<AuraApplyHook>(spell) != NULL);
        CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AuraApplyHook::Key), spell)));
    }
}

TEST(DruidTreeOfLife_TheMovedStacksTakeOneMoreUpToTheLimit)
{
    CHECK_EQ(Druid::MovedStacks(1, 3), uint32(2));
    CHECK_EQ(Druid::MovedStacks(3, 3), uint32(3));
    CHECK_EQ(Druid::MovedStacks(0, 3), uint32(0));
}

TEST(DruidTreeOfLife_TheTwoLifebloomsCountUnderOneLimit)
{
    CHECK_EQ(AuraTargetLimitGroup(33763), uint32(33763));
    CHECK_EQ(AuraTargetLimitGroup(94447), uint32(33763));
    CHECK_EQ(AuraTargetLimitGroup(44457), uint32(44457));
    CHECK_EQ(AuraTargetLimit(94447), uint32(1));
    CHECK_EQ(AuraTargetLimitLiftedBy(94447), uint32(33891));
    CHECK_EQ(AuraTargetLimitLiftedBy(44457), uint32(0));
}

TEST(DruidTreeOfLife_TheTwoLifebloomsShareTheCastersSlot)
{
    CHECK(Spells::SharesCastersSlot(33763, 94447));
    CHECK(Spells::SharesCastersSlot(94447, 33763));
    CHECK(!Spells::SharesCastersSlot(33763, 33763));
    CHECK(!Spells::SharesCastersSlot(94447, 94447));
    CHECK(!Spells::SharesCastersSlot(33763, 774));
}

TEST(DruidTreeOfLife_OnlyTheFormsPassiveSwapsACast)
{
    CHECK(Spells::DummyAuraSwapsSpell(81098));
    CHECK(!Spells::DummyAuraSwapsSpell(81097));
    CHECK(!Spells::DummyAuraSwapsSpell(33891));
    CHECK(!Spells::DummyAuraSwapsSpell(0));
}
