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
#include "spells/classes/druid/feral/FormItems.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/hooks/OnProcHook.h"
#include "support/SpellHandlerGolden.h"

#include <utility>

/**
 * @file DruidFormItemsTest.cpp
 * @brief The form items (spells/classes/druid/feral/FormItems.cpp): their rows and what each casts in every form.
 */

TEST(DruidFormItems_TwoRows)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Druid::RegisterFormItems(registry), uint32(2));
    CHECK_EQ(registry.Count(), std::size_t(2));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(OnProcHook::Key), uint32(37336))));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(OnProcHook::Key), uint32(67353))));
}

TEST(DruidFormItems_TheAnswerOfEveryForm)
{
    struct Row { ShapeshiftForm form; uint32 trinket; uint32 relic; };
    Row const rows[] =
    {
        { FORM_NONE, 37344, 0 },    { FORM_CAT, 37341, 67355 },   { FORM_BEAR, 37340, 67354 },
        { FORM_TREE, 37342, 0 },    { FORM_MOONKIN, 37343, 0 },   { FORM_TRAVEL, 0, 0 },
        { FORM_AQUA, 0, 0 },        { FORM_FLIGHT, 0, 0 },        { FORM_FLIGHT_EPIC, 0, 0 },
    };
    for (Row const& row : rows)
    {
        CHECK_EQ(Druid::FormTrinketAnswer(row.form), row.trinket);
        CHECK_EQ(Druid::FormRelicAnswer(row.form), row.relic);
    }
}
