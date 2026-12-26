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
#include "spells/classes/druid/restoration/Nourish.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/hooks/DamageDoneHook.h"
#include "support/SpellHandlerGolden.h"

#include <utility>

/**
 * @file DruidNourishTest.cpp
 * @brief Nourish (spells/classes/druid/restoration/Nourish.cpp): the multiplier and the row.
 */

TEST(DruidNourish_MultiplierByHealsAndIdol)
{
    CHECK(Druid::NourishMultiplier(0, 0) == 1.0f);
    CHECK(Druid::NourishMultiplier(0, 5) == 1.0f);
    CHECK(Druid::NourishMultiplier(1, 0) == 1.2f);
    CHECK(Druid::NourishMultiplier(4, 0) == 1.2f);
    float const two = Druid::NourishMultiplier(2, 5);
    CHECK(two > 1.3199f && two < 1.3201f);
    float const four = Druid::NourishMultiplier(4, 5);
    CHECK(four > 1.4399f && four < 1.4401f);
}

TEST(DruidNourish_RegistersItsRows)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Druid::RegisterNourish(registry), uint32(1));
    CHECK_EQ(registry.Count(), std::size_t(1));

    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(registry.Find<DamageDoneHook>(50464) != NULL);
    CHECK(game.Find<DamageDoneHook>(50464) != NULL);
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(DamageDoneHook::Key), uint32(50464))));
}
