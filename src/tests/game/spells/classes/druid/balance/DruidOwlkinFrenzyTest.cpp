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
 * @file DruidOwlkinFrenzyTest.cpp
 * @brief Owlkin Frenzy (spells/classes/druid/balance/OwlkinFrenzy.cpp): its rows and which hits start it.
 */

#include "support/TestHarness.h"
#include "spells/classes/druid/balance/OwlkinFrenzy.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/hooks/CheckProcHook.h"
#include "support/SpellHandlerGolden.h"

#include <utility>

TEST(DruidOwlkinFrenzy_TheFileHoldsARowForEachRankInTheGameAndTheGolden)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Druid::RegisterOwlkinFrenzy(registry), uint32(3));
    CHECK_EQ(registry.Count(), std::size_t(3));

    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    for (uint32 rank : { 48389u, 48392u, 48393u })
    {
        CHECK(registry.Find<CheckProcHook>(rank) != NULL);
        CHECK(game.Find<CheckProcHook>(rank) == registry.Find<CheckProcHook>(rank));
        CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(CheckProcHook::Key), rank)));
    }
}

TEST(DruidOwlkinFrenzy_AHitInMoonkinFormStartsItAbsorbedOrNot)
{
    CHECK(Druid::StartsFrenzy(true, 100, 0));
    CHECK(Druid::StartsFrenzy(true, 0, 100));
    CHECK(!Druid::StartsFrenzy(true, 0, 0));
    CHECK(!Druid::StartsFrenzy(false, 100, 0));
    CHECK(!Druid::StartsFrenzy(false, 0, 100));
}
