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
#include "spells/classes/druid/restoration/MasterShapeshifter.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/hooks/AuraApplyHook.h"
#include "spells/hooks/AuraRemoveHook.h"
#include "support/SpellHandlerGolden.h"

#include <utility>

/**
 * @file DruidMasterShapeshifterTest.cpp
 * @brief Master Shapeshifter (spells/classes/druid/restoration/MasterShapeshifter.cpp): the buff of each form, the
 * forms the talent's healing leaves out and the talent's rows.
 */

TEST(DruidMasterShapeshifter_BearCatAndMoonkinHaveABuff)
{
    CHECK_EQ(Druid::MasterShapeshifterBuff(FORM_BEAR), uint32(48418));
    CHECK_EQ(Druid::MasterShapeshifterBuff(FORM_CAT), uint32(48420));
    CHECK_EQ(Druid::MasterShapeshifterBuff(FORM_MOONKIN), uint32(48421));
    for (ShapeshiftForm form : { FORM_NONE, FORM_TREE, FORM_TRAVEL, FORM_AQUA, FORM_FLIGHT, FORM_FLIGHT_EPIC })
    {
        CHECK_EQ(Druid::MasterShapeshifterBuff(form), uint32(0));
    }
}

TEST(DruidMasterShapeshifter_TheExcludeMaskLeavesCasterAndTreeIn)
{
    uint32 const mask = 0x5400001D;             // 48411's exclude mask in the client's data
    CHECK(!Druid::ExcludedIn(mask, FORM_NONE));
    CHECK(!Druid::ExcludedIn(mask, FORM_TREE));
    for (ShapeshiftForm form : { FORM_CAT, FORM_TRAVEL, FORM_AQUA, FORM_BEAR, FORM_FLIGHT, FORM_FLIGHT_EPIC,
                                 FORM_MOONKIN })
    {
        CHECK(Druid::ExcludedIn(mask, form));
    }
}

TEST(DruidMasterShapeshifter_TheTalentHasBothRows)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Druid::RegisterMasterShapeshifter(registry), uint32(2));
    CHECK_EQ(registry.Count(), std::size_t(2));

    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(game.Find<AuraApplyHook>(Druid::MASTER_SHAPESHIFTER) != NULL);
    CHECK(game.Find<AuraRemoveHook>(Druid::MASTER_SHAPESHIFTER) != NULL);
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AuraApplyHook::Key), Druid::MASTER_SHAPESHIFTER)));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AuraRemoveHook::Key), Druid::MASTER_SHAPESHIFTER)));
}
