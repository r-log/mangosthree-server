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
#include "spells/classes/druid/feral/FeralSets.h"
#include "spells/data/SpellMgr.h"
#include "spells/data/tables/StackingTables.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/hooks/AfterCastHook.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/OnProcHook.h"
#include "combat/SpellBonus.h"
#include "support/SpellHandlerGolden.h"

#include <utility>

/**
 * @file DruidFeralSetsTest.cpp
 * @brief The Feral set bonuses (spells/classes/druid/feral/FeralSets.cpp): their leaves, their rows and the pair
 * Strength of the Panther stands in.
 */

TEST(DruidFeralSets_FieryClawsBurnsATenthOverItsTicks)
{
    CHECK_EQ(Combat::HitShareTick(1000, 1.0f, 10, 2), 50);
    CHECK_EQ(Combat::HitShareTick(1080, 1.08f, 10, 2), 50);
    CHECK_EQ(Combat::HitShareTick(1000, 0.0f, 10, 2), 50);
    CHECK_EQ(Combat::HitShareTick(19, 1.0f, 10, 2), 0);
    CHECK_EQ(Combat::HitShareTick(1000, 1.0f, 10, 0), 0);
}

TEST(DruidFeralSets_AFinisherHasItsChanceForEachComboPoint)
{
    CHECK_EQ(Druid::FinisherChance(20.0f, 0), 0);
    CHECK_EQ(Druid::FinisherChance(20.0f, 1), 20);
    CHECK_EQ(Druid::FinisherChance(20.0f, 5), 100);
    CHECK_EQ(Druid::FinisherChance(30.0f, 5), 100);
}

TEST(DruidFeralSets_StrengthOfThePantherStandsBesideItsIconMates)
{
    CHECK(Spells::StandsBesideIconMates(90166));
}

TEST(DruidFeralSets_FieryClawsStandsBesideItsIconMates)
{
    CHECK(Spells::StandsBesideIconMates(99002));
}

TEST(DruidFeralSets_HasItsRows)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Druid::RegisterFeralSets(registry), uint32(8));
    CHECK_EQ(registry.Count(), std::size_t(8));

    std::pair<uint32, uint32> const keys[] =
    {
        { CheckProcHook::Key, 64752 }, { CheckProcHook::Key, 90165 }, { CheckProcHook::Key, 99001 },
        { OnProcHook::Key, 90165 }, { OnProcHook::Key, 99001 },
        { AfterCastHook::Key, 1079 }, { AfterCastHook::Key, 22570 }, { AfterCastHook::Key, 52610 },
    };
    for (std::pair<uint32, uint32> const& key : keys)
    {
        CHECK(SpellHandlerGolden::Holds(key));
    }
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(game.Find<CheckProcHook>(64752) != NULL);
    CHECK(game.Find<CheckProcHook>(90165) != NULL);
    CHECK(game.Find<OnProcHook>(90165) != NULL);
    CHECK(game.Find<CheckProcHook>(99001) != NULL);
    CHECK(game.Find<OnProcHook>(99001) != NULL);
    CHECK(game.Find<AfterCastHook>(1079) != NULL);
    CHECK(game.Find<AfterCastHook>(22570) != NULL);
    CHECK(game.Find<AfterCastHook>(52610) != NULL);
}
