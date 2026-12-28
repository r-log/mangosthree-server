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
#include "spells/classes/druid/restoration/HealerSets.h"
#include "data/dbc/SharedDefines.h"
#include "spells/data/tables/AuraRuleTables.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/OnProcHook.h"
#include "spells/hooks/SelectTargetsHook.h"
#include "support/SpellHandlerGolden.h"

#include <utility>

/**
 * @file DruidHealerSetsTest.cpp
 * @brief The older sets, idols and trinkets (spells/classes/druid/restoration/HealerSets.cpp): the rows and the cost
 * refund, and the druid's rows of the aura states.
 */

TEST(DruidHealerSets_RegistersItsRows)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Druid::RegisterHealerSets(registry), uint32(11));
    CHECK_EQ(registry.Count(), std::size_t(11));

    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    for (uint32 spell : { 28716u, 28719u, 28744u, 28847u, 37288u, 37295u, 40442u, 70664u })
    {
        CHECK(registry.Find<OnProcHook>(spell) != NULL);
        CHECK(game.Find<OnProcHook>(spell) != NULL);
        CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(OnProcHook::Key), spell)));
    }
    for (uint32 spell : { 37288u, 37295u })
    {
        CHECK(game.Find<CheckProcHook>(spell) != NULL);
        CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(CheckProcHook::Key), spell)));
    }
    CHECK(game.Find<SelectTargetsHook>(70691) != NULL);
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(SelectTargetsHook::Key), uint32(70691))));
}

TEST(DruidHealerSets_TheRefundIsAShareOfThePercentCost)
{
    CHECK_EQ(Druid::CostRefund(18635, 30, 30), 1677);       // 30% of base mana is 5590, and 30% of that
    CHECK_EQ(Druid::CostRefund(1000, 35, 30), 105);
    CHECK_EQ(Druid::CostRefund(1000, 0, 30), 0);
    CHECK_EQ(Druid::CostRefund(1000, 35, 0), 0);
    CHECK_EQ(Druid::CostRefund(1000, 35, -30), 0);
}

TEST(DruidHealerSets_TheDruidsHealsAndFaerieFireGiveTheirAuraStates)
{
    for (uint32 spell : { 774u, 8936u, 70691u, 90801u })
    {
        CHECK_EQ(int(Spells::HolderAuraState(spell)), int(AURA_STATE_SWIFTMEND));
    }
    CHECK_EQ(int(Spells::HolderAuraState(91565)), int(AURA_STATE_FAERIE_FIRE));
    // Rejuvenation's instant heal is no aura, and a hunter's sting gives no state.
    CHECK_EQ(int(Spells::HolderAuraState(64801)), int(Spells::NoAuraState));
    CHECK_EQ(int(Spells::HolderAuraState(1978)), int(Spells::NoAuraState));
}
