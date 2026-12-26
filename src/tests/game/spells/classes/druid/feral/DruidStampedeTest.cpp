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
#include "spells/classes/druid/feral/Stampede.h"
#include "spells/data/tables/StackingTables.h"
#include "spells/data/tables/TargetingTables.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/hooks/AfterCastHook.h"
#include "spells/hooks/AuraRemoveHook.h"
#include "spells/hooks/CheckProcHook.h"
#include "support/SpellHandlerGolden.h"

#include <utility>

/**
 * @file DruidStampedeTest.cpp
 * @brief Stampede (spells/classes/druid/feral/Stampede.cpp): its leaves, its rows and the two tables it asks.
 */

TEST(DruidStampede_EachRankHasItsBuffs)
{
    CHECK_EQ(Druid::StampedeStrike(78892), uint32(81021));
    CHECK_EQ(Druid::StampedeStrike(78893), uint32(81022));
    CHECK_EQ(Druid::StampedeStrike(0), uint32(0));
    CHECK_EQ(Druid::StampedeHaste(78892), uint32(81016));
    CHECK_EQ(Druid::StampedeHaste(78893), uint32(81017));
    CHECK_EQ(Druid::StampedeHaste(0), uint32(0));
}

TEST(DruidStampede_HasItsRows)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Druid::RegisterStampede(registry), uint32(7));
    CHECK_EQ(registry.Count(), std::size_t(7));

    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    for (uint32 spell : { uint32(49376), uint32(16979), uint32(5217) })
    {
        CHECK(registry.Find<AfterCastHook>(spell) != NULL);
        CHECK(game.Find<AfterCastHook>(spell) == registry.Find<AfterCastHook>(spell));
        CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AfterCastHook::Key), spell)));
    }
    for (uint32 spell : { uint32(81021), uint32(81022) })
    {
        CHECK(registry.Find<AuraRemoveHook>(spell) != NULL);
        CHECK(game.Find<AuraRemoveHook>(spell) == registry.Find<AuraRemoveHook>(spell));
        CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AuraRemoveHook::Key), spell)));
        CHECK(registry.Find<CheckProcHook>(spell) != NULL);
        CHECK(game.Find<CheckProcHook>(spell) == registry.Find<CheckProcHook>(spell));
        CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(CheckProcHook::Key), spell)));
    }
}

TEST(DruidStampede_OfTheTenFromBehindSpellsFourStrikeFromAnySide)
{
    for (uint32 spell : { uint32(1329), uint32(2764), uint32(9005), uint32(81170) })
    {
        CHECK(Spells::StrikesFromAnySide(spell));
    }
    for (uint32 spell : { uint32(53), uint32(703), uint32(5221), uint32(6785), uint32(8676), uint32(23959) })
    {
        CHECK(!Spells::StrikesFromAnySide(spell));
    }
}

TEST(DruidStampede_ItsBuffsStandBesideTheSpellsOfTheirIcon)
{
    for (uint32 spell : { uint32(81016), uint32(81017), uint32(81021), uint32(81022) })
    {
        CHECK(Spells::StandsBesideIconMates(spell));
    }
}
