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
#include "spells/classes/druid/restoration/NaturesBounty.h"
#include "spells/data/tables/AuraRuleTables.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/hooks/AuraApplyHook.h"
#include "spells/hooks/AuraRemoveHook.h"
#include "support/SpellHandlerGolden.h"

#include <utility>

/**
 * @file DruidNaturesBountyTest.cpp
 * @brief Nature's Bounty (spells/classes/druid/restoration/NaturesBounty.cpp): the count it asks, its buff's place in
 * the never-saved table and the row.
 */

TEST(DruidNaturesBounty_ThreeRejuvenationsGiveTheRanksHaste)
{
    CHECK_EQ(Druid::NourishHaste(0, 30), int32(0));
    CHECK_EQ(Druid::NourishHaste(2, 30), int32(0));
    CHECK_EQ(Druid::NourishHaste(3, 10), int32(10));
    CHECK_EQ(Druid::NourishHaste(9, 30), int32(30));
}

TEST(DruidNaturesBounty_ItsBuffIsNeverSaved)
{
    CHECK(Spells::HolderIsNeverSaved(96206));
    CHECK(Spells::HolderIsNeverSaved(81098));
    CHECK(!Spells::HolderIsNeverSaved(774));
    CHECK(!Spells::HolderIsNeverSaved(33891));
}

TEST(DruidNaturesBounty_RegistersItsRows)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Druid::RegisterNaturesBounty(registry), uint32(6));
    CHECK_EQ(registry.Count(), std::size_t(6));

    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(registry.Find<AuraRemoveHook>(774) != NULL);
    CHECK(game.Find<AuraRemoveHook>(774) != NULL);
    for (uint32 spell : { 774u, 70691u, 17074u, 17075u, 17076u })
    {
        CHECK(game.Find<AuraRemoveHook>(spell) != NULL);
        CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AuraRemoveHook::Key), spell)));
    }
    CHECK(game.Find<AuraApplyHook>(70691) != NULL);
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AuraApplyHook::Key), uint32(70691))));
}
