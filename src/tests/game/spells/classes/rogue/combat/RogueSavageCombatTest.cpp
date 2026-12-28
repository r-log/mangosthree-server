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
#include "spells/classes/rogue/combat/SavageCombat.h"
#include "spells/data/tables/StackingTables.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/hooks/AuraApplyHook.h"
#include "spells/hooks/AuraRemoveHook.h"
#include "spells/hooks/CheckProcHook.h"
#include "support/SpellHandlerGolden.h"

#include <utility>

/**
 * @file RogueSavageCombatTest.cpp
 * @brief Savage Combat's rows, its lasting poisons and what its debuffs stand beside.
 */

TEST(RogueSavageCombat_HasItsRows)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Rogue::RegisterSavageCombat(registry), uint32(10));
    CHECK_EQ(registry.Count(), std::size_t(10));
    for (uint32 rank : { 51682u, 58413u })
    {
        CHECK(SpellHandlerRegistry::Game().Find<CheckProcHook>(rank) != NULL);
        CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(CheckProcHook::Key), rank)));
    }
    CHECK(SpellHandlerRegistry::Game().Find<AuraApplyHook>(58683) != NULL);
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AuraApplyHook::Key), uint32(58683))));
    for (uint32 poison : { 2818u, 3409u, 5760u, 13218u })
    {
        CHECK(SpellHandlerRegistry::Game().Find<AuraRemoveHook>(poison) != NULL);
        CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AuraRemoveHook::Key), poison)));
        // Deadly Poison stands per rogue, so none takes another's place
        CHECK((SpellHandlerRegistry::Game().Find<AuraApplyHook>(poison) != NULL) == (poison != 2818u));
    }
}

TEST(RogueSavageCombat_TheLastingPoisons)
{
    for (uint32 poison : { 2818u, 3409u, 5760u, 13218u })
    {
        CHECK(Rogue::IsLastingPoison(poison));
    }
    // Instant Poison leaves no aura; 58683 is the debuff itself
    for (uint32 other : { 0u, 8680u, 2823u, 3408u, 58683u })
    {
        CHECK(!Rogue::IsLastingPoison(other));
    }
}

TEST(RogueSavageCombat_EachRoguesDebuffStandsAndCountsOnce)
{
    for (uint32 spell : { 58683u, 58684u })
    {
        CHECK(Spells::TakenPercentCountsOnce(spell));
    }
    CHECK(!Spells::TakenPercentCountsOnce(1490));
}

TEST(RogueSavageCombat_ItsDebuffsStandBesideScarletFever)
{
    for (uint32 spell : { 58683u, 58684u })
    {
        CHECK(Spells::StandsBesideIconMates(spell));
    }
    // the two ranks of Scarlet Fever still replace each other
    for (uint32 spell : { 81130u, 96265u })
    {
        CHECK(!Spells::StandsBesideIconMates(spell));
    }
}
