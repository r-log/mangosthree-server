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
#include "spells/classes/druid/feral/Rip.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/hooks/AfterHitHook.h"
#include "spells/hooks/AuraAmountHook.h"
#include "support/SpellHandlerGolden.h"

#include <utility>

/**
 * @file DruidRipTest.cpp
 * @brief Rip (spells/classes/druid/feral/Rip.cpp): its leaves and its rows, Glyph of Bloodletting's among them.
 */

TEST(DruidRip_AttackPowerGrowsWithTheComboPoints)
{
    CHECK_EQ(Druid::RipAttackPowerPart(10000.0f, 0), 0);
    CHECK_EQ(Druid::RipAttackPowerPart(10000.0f, 1), 207);
    CHECK_EQ(Druid::RipAttackPowerPart(10000.0f, 5), 1035);
}

TEST(DruidRip_BloodlettingAddsUpToItsLimit)
{
    CHECK_EQ(Druid::BloodlettingMs(0, 2, 6), 2000);
    CHECK_EQ(Druid::BloodlettingMs(4000, 2, 6), 2000);
    CHECK_EQ(Druid::BloodlettingMs(5000, 2, 6), 1000);
    CHECK_EQ(Druid::BloodlettingMs(6000, 2, 6), 0);
    CHECK_EQ(Druid::BloodlettingMs(8000, 2, 6), 0);
}

TEST(DruidRip_HasItsRows)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Druid::RegisterRip(registry), uint32(3));
    CHECK_EQ(registry.Count(), std::size_t(3));

    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(registry.Find<AuraAmountHook>(1079) != NULL);
    CHECK(game.Find<AuraAmountHook>(1079) != NULL);
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AuraAmountHook::Key), uint32(1079))));
    for (uint32 strike : { uint32(5221), uint32(33876) })
    {
        CHECK(registry.Find<AfterHitHook>(strike) != NULL);
        CHECK(game.Find<AfterHitHook>(strike) != NULL);
        CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AfterHitHook::Key), strike)));
    }
}
