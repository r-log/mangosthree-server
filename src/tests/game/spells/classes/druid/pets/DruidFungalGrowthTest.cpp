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
#include "data/dbc/DBCStructure.h"
#include "data/dbc/SharedDefines.h"
#include "data/stores/ServerSpellStore.h"
#include "spells/classes/druid/pets/FungalGrowth.h"
#include "spells/data/tables/DamageTables.h"
#include "spells/data/tables/StackingTables.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/hooks/PetDeathHook.h"
#include "spells/hooks/SelectTargetsHook.h"
#include "support/SpellHandlerGolden.h"

#include <utility>

/**
 * @file DruidFungalGrowthTest.cpp
 * @brief Fungal Growth (spells/classes/druid/pets/FungalGrowth.cpp): each creature's aura, the hits that start no
 * combat, and the rows.
 */

TEST(DruidFungalGrowth_EachCreatureWearsTheAuraOfItsRank)
{
    CHECK_EQ(Druid::GrowthAura(43497), uint32(81289));
    CHECK_EQ(Druid::GrowthAura(43484), uint32(81282));
    CHECK_EQ(Druid::GrowthAura(47649), uint32(0));
    CHECK_EQ(Druid::GROWTH_YARDS, 8.0f);
}

TEST(DruidFungalGrowth_NeitherSlowDrawsIntoCombat)
{
    ServerSpell row;
    SpellEntry& spell = row.Entry();
    spell.ID = 81281;
    CHECK(!Spells::DrawsIntoCombat(spell));
    spell.ID = 81288;
    CHECK(!Spells::DrawsIntoCombat(spell));
}

TEST(DruidFungalGrowth_AnyOtherSpellDrawsIntoCombatUnlessItsAttributeSaysNo)
{
    ServerSpell row;
    SpellEntry& spell = row.Entry();
    spell.ID = 78777;
    CHECK(Spells::DrawsIntoCombat(spell));
    spell.AttributesExC = SPELL_ATTR_EX3_NO_INITIAL_AGGRO;
    CHECK(!Spells::DrawsIntoCombat(spell));
}

TEST(DruidFungalGrowth_OnlyTheTwoSlowsLeaveATargetInStealth)
{
    CHECK(Spells::IsGroundSlowUnnoticed(81281));
    CHECK(Spells::StandsBesideIconMates(81281));
    CHECK(Spells::StandsBesideIconMates(81288));
    CHECK(Spells::IsGroundSlowUnnoticed(81288));
    CHECK(!Spells::IsGroundSlowUnnoticed(78777));
    CHECK(!Spells::IsGroundSlowUnnoticed(1130));            // Hunter's Mark, which draws no aggro
}

TEST(DruidFungalGrowth_TheSlowsAndTheTreantHaveTheirRows)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Druid::RegisterFungalGrowth(registry), uint32(3));
    CHECK_EQ(registry.Count(), std::size_t(3));

    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(game.Find<SelectTargetsHook>(81281) != NULL);
    CHECK(game.Find<SelectTargetsHook>(81288) != NULL);
    CHECK(game.Find<PetDeathHook>(33831) != NULL);
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(SelectTargetsHook::Key), uint32(81281))));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(SelectTargetsHook::Key), uint32(81288))));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(PetDeathHook::Key), uint32(33831))));
}
