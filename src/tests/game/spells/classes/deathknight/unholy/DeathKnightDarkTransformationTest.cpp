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

/// Tests of deathknight/unholy/ShadowInfusion.cpp and DarkTransformation.cpp: the nine rows they register (in the
/// game's table and the golden too) and the rule of which events give a stack. The casts need a map: a scenario of the
/// death knight's campaign judges them.

#include "support/TestHarness.h"
#include "support/SpellHandlerGolden.h"
#include "spells/classes/deathknight/unholy/DarkTransformation.h"
#include "spells/classes/deathknight/unholy/ShadowInfusion.h"
#include "spells/data/SpellMgr.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/hooks/AuraApplyHook.h"
#include "spells/hooks/AuraRemoveHook.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/OnProcHook.h"
#include "spells/hooks/PeriodicTickHook.h"

#include <cstddef>
#include <utility>

TEST(DeathKnightShadowInfusion_TheFileHoldsEightRows)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(DeathKnight::RegisterShadowInfusion(registry), uint32(8));
    CHECK_EQ(registry.Count(), std::size_t(8));
    CHECK_EQ(registry.CountAt(CheckProcHook::Key), std::size_t(3));
    CHECK_EQ(registry.CountAt(OnProcHook::Key), std::size_t(3));
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    for (uint32 spellId : { 48965u, 49571u, 49572u })
    {
        CHECK(registry.Find<CheckProcHook>(spellId) != NULL);
        CHECK(game.Find<CheckProcHook>(spellId) == registry.Find<CheckProcHook>(spellId));
        CHECK(game.Find<OnProcHook>(spellId) == registry.Find<OnProcHook>(spellId));
        CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(CheckProcHook::Key), spellId)));
        CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(OnProcHook::Key), spellId)));
    }
    CHECK(game.Find<AuraRemoveHook>(91342) == registry.Find<AuraRemoveHook>(91342));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AuraRemoveHook::Key), uint32(91342))));
    CHECK(registry.Find<PeriodicTickHook>(93426) != NULL);
    CHECK(game.Find<PeriodicTickHook>(93426) == registry.Find<PeriodicTickHook>(93426));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(PeriodicTickHook::Key), uint32(93426))));
}

TEST(DeathKnightDarkTransformation_TheFileHoldsOneApplyRow)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(DeathKnight::RegisterDarkTransformation(registry), uint32(1));
    CHECK_EQ(registry.Count(), std::size_t(1));
    CHECK(registry.Find<AuraApplyHook>(63560) != NULL);
    CHECK(SpellHandlerRegistry::Game().Find<AuraApplyHook>(63560) == registry.Find<AuraApplyHook>(63560));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AuraApplyHook::Key), uint32(63560))));
}

TEST(DeathKnightShadowInfusion_ALandedCoilOnAnEnemyOrOnTheGhoulGivesAStack)
{
    CHECK(DeathKnight::ShadowInfusionAnswers(47632, PROC_EX_NORMAL_HIT, 100, 0, false));
    CHECK(DeathKnight::ShadowInfusionAnswers(47632, PROC_EX_CRITICAL_HIT, 100, 0, false));
    CHECK(DeathKnight::ShadowInfusionAnswers(47632, PROC_EX_NORMAL_HIT, 0, 100, false));
    CHECK(DeathKnight::ShadowInfusionAnswers(47633, PROC_EX_NORMAL_HIT, 100, 0, true));
    CHECK(!DeathKnight::ShadowInfusionAnswers(47632, PROC_EX_NORMAL_HIT, 0, 0, false));
    CHECK(!DeathKnight::ShadowInfusionAnswers(47633, PROC_EX_NORMAL_HIT, 0, 0, true));
    CHECK(!DeathKnight::ShadowInfusionAnswers(47633, PROC_EX_NORMAL_HIT, 100, 0, false));
    CHECK(!DeathKnight::ShadowInfusionAnswers(47632, PROC_EX_MISS, 100, 0, false));
    CHECK(!DeathKnight::ShadowInfusionAnswers(47632, PROC_EX_CAST_END, 100, 0, false));
    CHECK(!DeathKnight::ShadowInfusionAnswers(47541, PROC_EX_NORMAL_HIT, 100, 0, false));
}
