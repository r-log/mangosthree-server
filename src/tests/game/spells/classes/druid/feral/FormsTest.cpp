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
#include "spells/classes/druid/feral/Forms.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/hooks/AuraApplyHook.h"
#include "spells/hooks/AuraRemoveHook.h"
#include "support/SpellHandlerGolden.h"

#include <utility>

/**
 * @file FormsTest.cpp
 * @brief The druid's forms (spells/classes/druid/feral/Forms.cpp): the form each form spell gives and the rows that
 * hand the forms on to the mechanics that follow them.
 */

TEST(DruidForms_EachFormSpellGivesItsForm)
{
    CHECK_EQ(int(Druid::FormOfSpell(768)), int(FORM_CAT));
    CHECK_EQ(int(Druid::FormOfSpell(5487)), int(FORM_BEAR));
    CHECK_EQ(int(Druid::FormOfSpell(783)), int(FORM_TRAVEL));
    CHECK_EQ(int(Druid::FormOfSpell(1066)), int(FORM_AQUA));
    CHECK_EQ(int(Druid::FormOfSpell(24858)), int(FORM_MOONKIN));
    CHECK_EQ(int(Druid::FormOfSpell(33891)), int(FORM_TREE));
    CHECK_EQ(int(Druid::FormOfSpell(33943)), int(FORM_FLIGHT));
    CHECK_EQ(int(Druid::FormOfSpell(40120)), int(FORM_FLIGHT_EPIC));
    CHECK_EQ(int(Druid::FormOfSpell(1)), int(FORM_NONE));
}

TEST(DruidForms_EveryFormSpellHasBothRows)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Druid::RegisterForms(registry), uint32(16));
    CHECK_EQ(registry.Count(), std::size_t(16));
    CHECK_EQ(registry.CountAt(AuraApplyHook::Key), std::size_t(8));
    CHECK_EQ(registry.CountAt(AuraRemoveHook::Key), std::size_t(8));

    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    for (uint32 form : Druid::FORM_SPELLS)
    {
        CHECK(registry.Find<AuraApplyHook>(form) != NULL);
        CHECK(registry.Find<AuraRemoveHook>(form) != NULL);
        CHECK(game.Find<AuraApplyHook>(form) != NULL);
        CHECK(game.Find<AuraRemoveHook>(form) != NULL);
        CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AuraApplyHook::Key), form)));
        CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AuraRemoveHook::Key), form)));
    }
}
