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
#include "spells/classes/druid/restoration/HeartOfTheWild.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/hooks/AttackPowerHook.h"
#include "spells/hooks/AuraAmountHook.h"
#include "spells/hooks/AuraApplyHook.h"
#include "spells/hooks/AuraRemoveHook.h"
#include "support/SpellHandlerGolden.h"

#include <utility>

/**
 * @file DruidHeartOfTheWildTest.cpp
 * @brief Heart of the Wild (spells/classes/druid/restoration/HeartOfTheWild.cpp): Bear Form's stamina with the talent
 * and the rows.
 */

TEST(DruidHeartOfTheWild_BearStaminaMultipliesTheTwoPercents)
{
    CHECK_EQ(Druid::BearStamina(20, 0), 20);
    CHECK_EQ(Druid::BearStamina(20, 2), 22);            // 22.4
    CHECK_EQ(Druid::BearStamina(20, 4), 25);            // 24.8
    CHECK_EQ(Druid::BearStamina(20, 6), 27);            // 27.2
}

TEST(DruidHeartOfTheWild_HoldsItsEightRows)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Druid::RegisterHeartOfTheWild(registry), uint32(8));
    CHECK_EQ(registry.Count(), std::size_t(8));

    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(game.Find<AttackPowerHook>(768) != NULL);
    CHECK(game.Find<AuraAmountHook>(1178) != NULL);
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AttackPowerHook::Key), uint32(768))));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AuraAmountHook::Key), uint32(1178))));
    for (uint32 rank : Druid::HEART_OF_THE_WILD)
    {
        CHECK(game.Find<AuraApplyHook>(rank) != NULL);
        CHECK(game.Find<AuraRemoveHook>(rank) != NULL);
        CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AuraApplyHook::Key), rank)));
        CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AuraRemoveHook::Key), rank)));
    }
}
