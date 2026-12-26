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


/**
 * @file DruidPrimalMadnessTest.cpp
 * @brief Primal Madness (spells/classes/druid/feral/PrimalMadness.cpp): its leaves, its icon lines and its rows.
 */

#include "support/TestHarness.h"
#include "spells/classes/druid/feral/PrimalMadness.h"
#include "spells/data/tables/StackingTables.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/hooks/AuraApplyHook.h"
#include "spells/hooks/AuraRemoveHook.h"
#include "spells/hooks/CheckProcHook.h"
#include "support/SpellHandlerGolden.h"

#include <utility>

TEST(DruidPrimalMadness_EachRankHasItsBuff)
{
    CHECK_EQ(Druid::PrimalMadnessBuff(80316), uint32(80879));
    CHECK_EQ(Druid::PrimalMadnessBuff(80317), uint32(80886));
    CHECK_EQ(Druid::PrimalMadnessBuff(0), uint32(0));
    CHECK_EQ(Druid::PrimalMadnessBuff(80879), uint32(0));
}

TEST(DruidPrimalMadness_TheEnergyItGaveGoesNoLowerThanNone)
{
    CHECK_EQ(Druid::EnergyAfterMadness(120, 20), uint32(100));
    CHECK_EQ(Druid::EnergyAfterMadness(10, 20), uint32(0));
    CHECK_EQ(Druid::EnergyAfterMadness(20, 20), uint32(0));
    CHECK_EQ(Druid::EnergyAfterMadness(50, 0), uint32(50));
}

TEST(DruidPrimalMadness_OnlyBerserkInBearFormGivesRage)
{
    CHECK(Druid::PrimalMadnessRages(50334, FORM_BEAR));
    CHECK(!Druid::PrimalMadnessRages(50334, FORM_CAT));
    CHECK(!Druid::PrimalMadnessRages(22812, FORM_BEAR));
    CHECK(!Druid::PrimalMadnessRages(5229, FORM_BEAR));
}

TEST(DruidPrimalMadness_TheBuffsStandBesideTheirIconMates)
{
    CHECK(Spells::StandsBesideIconMates(80879));
    CHECK(Spells::StandsBesideIconMates(80886));
}

TEST(DruidPrimalMadness_TheFileHoldsItsRowsInTheGameAndTheGolden)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Druid::RegisterPrimalMadness(registry), uint32(6));
    CHECK_EQ(registry.Count(), std::size_t(6));

    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    for (uint32 cooldown : { 5217u, 50334u })
    {
        CHECK(game.Find<AuraApplyHook>(cooldown) != NULL);
        CHECK(game.Find<AuraApplyHook>(cooldown) == registry.Find<AuraApplyHook>(cooldown));
        CHECK(game.Find<AuraRemoveHook>(cooldown) == registry.Find<AuraRemoveHook>(cooldown));
        CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AuraApplyHook::Key), cooldown)));
        CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AuraRemoveHook::Key), cooldown)));
    }
    for (uint32 rank : { 80316u, 80317u })
    {
        CHECK(game.Find<CheckProcHook>(rank) != NULL);
        CHECK(game.Find<CheckProcHook>(rank) == registry.Find<CheckProcHook>(rank));
        CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(CheckProcHook::Key), rank)));
    }
}
