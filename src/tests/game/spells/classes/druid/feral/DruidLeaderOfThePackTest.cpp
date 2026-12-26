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
#include "spells/classes/druid/feral/LeaderOfThePack.h"
#include "spells/data/SpellMgr.h"
#include "spells/data/tables/ProcTables.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/handlers/UnitAuraProcHandlerHandlers.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/OnProcHook.h"
#include "support/SpellHandlerGolden.h"

#include <utility>

/**
 * @file DruidLeaderOfThePackTest.cpp
 * @brief Leader of the Pack (spells/classes/druid/feral/LeaderOfThePack.cpp): its rows, its leaves and which auras a
 * Fury Swipe starts.
 */

TEST(DruidLeaderOfThePack_TheTalentHoldsItsTwoRowsAndTheCoreHoldsNoneOfTheAura)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Druid::RegisterLeaderOfThePack(registry), uint32(2));
    CHECK_EQ(registry.Count(), std::size_t(2));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(CheckProcHook::Key), uint32(17007))));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(OnProcHook::Key), uint32(17007))));
    CHECK(SpellHandlerRegistry::Game().Find<DummyAuraProcDruidSite>(24932) == NULL);
}

TEST(DruidLeaderOfThePack_CatAndBearFormAreTheFeralForms)
{
    CHECK(Druid::IsFeralForm(FORM_CAT));
    CHECK(Druid::IsFeralForm(FORM_BEAR));
    for (ShapeshiftForm form : { FORM_NONE, FORM_TREE, FORM_TRAVEL, FORM_AQUA, FORM_MOONKIN, FORM_FLIGHT })
    {
        CHECK(!Druid::IsFeralForm(form));
    }
}

TEST(DruidLeaderOfThePack_ACriticalHitInCatOrBearFormAloneIsAnswered)
{
    for (ShapeshiftForm form : { FORM_CAT, FORM_BEAR })
    {
        CHECK(Druid::IsCriticalStrikeOfTheForm(form, PROC_EX_CRITICAL_HIT));
        CHECK(!Druid::IsCriticalStrikeOfTheForm(form, PROC_EX_NORMAL_HIT));
        CHECK(!Druid::IsCriticalStrikeOfTheForm(form, PROC_EX_CAST_END));
    }
    for (ShapeshiftForm form : { FORM_NONE, FORM_TREE, FORM_MOONKIN })
    {
        CHECK(!Druid::IsCriticalStrikeOfTheForm(form, PROC_EX_CRITICAL_HIT));
    }
}

TEST(DruidLeaderOfThePack_APercentOfAMaximumIsWholePointsOfAnySize)
{
    CHECK_EQ(Druid::PercentOf(100000, 4), int32(4000));
    CHECK_EQ(Druid::PercentOf(99, 4), int32(3));
    CHECK_EQ(Druid::PercentOf(0, 8), int32(0));
    CHECK_EQ(Druid::PercentOf(4000000000u, 8), int32(320000000));
}

TEST(DruidLeaderOfThePack_AFurySwipeStartsOnlyTheAurasThatCanProcFromProcs)
{
    CHECK(TriggeredCastStartsProcs(80861));
    CHECK(TriggeredCastStartsProcsOf(80861, SPELL_ATTR_EX3_CAN_PROC_FROM_PROCS));
    CHECK(!TriggeredCastStartsProcsOf(80861, 0));
}
