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

/**
 * @file DruidThornsTest.cpp
 * @brief Thorns (spells/classes/druid/balance/Thorns.cpp): its row and its leaves.
 */

#include "support/TestHarness.h"
#include "spells/classes/druid/balance/Thorns.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/hooks/AuraAmountHook.h"
#include "support/SpellHandlerGolden.h"

#include <utility>

TEST(DruidThorns_TheFileHoldsItsRowsInTheGameAndTheGolden)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Druid::RegisterThorns(registry), uint32(1));
    CHECK_EQ(registry.Count(), std::size_t(1));

    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(registry.Find<AuraAmountHook>(467) != NULL);
    CHECK(game.Find<AuraAmountHook>(467) == registry.Find<AuraAmountHook>(467));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AuraAmountHook::Key), uint32(467))));
}

TEST(DruidThorns_TheShieldTakesSixteenPointEightPercentOfThePower)
{
    CHECK_EQ(Druid::ThornsShare(10000), 1680);
    CHECK_EQ(Druid::ThornsShare(5000), 840);
    CHECK_EQ(Druid::ThornsShare(3), 1);             // 0.504, rounded
    CHECK_EQ(Druid::ThornsShare(2), 0);
    CHECK_EQ(Druid::ThornsShare(0), 0);
    CHECK_EQ(Druid::ThornsShare(-500), 0);
}

TEST(DruidThorns_VengeancesAttackPowerIsTakenOffTimesTheMultiplier)
{
    CHECK_EQ(int(Druid::PowerWithoutVengeance(13000.0f, 3000, 1.0f)), 10000);
    CHECK_EQ(int(Druid::PowerWithoutVengeance(14300.0f, 3000, 1.1f) + 0.5f), 11000);
    CHECK_EQ(int(Druid::PowerWithoutVengeance(9000.0f, 0, 1.1f)), 9000);
}
