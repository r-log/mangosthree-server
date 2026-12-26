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
#include "spells/classes/druid/feral/RendAndTear.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/hooks/CritChanceHook.h"
#include "spells/hooks/DamageDoneHook.h"
#include "support/SpellHandlerGolden.h"

#include <utility>

/**
 * @file DruidRendAndTearTest.cpp
 * @brief Rend and Tear (spells/classes/druid/feral/RendAndTear.cpp): its leaf and its rows.
 */

TEST(DruidRendAndTear_DamageRisesOnABleedingTargetAlone)
{
    CHECK_EQ(Druid::RendAndTearDamage(1.0f, 20, true), 1.2f);
    CHECK_EQ(Druid::RendAndTearDamage(1.5f, 20, true), 1.8f);
    CHECK_EQ(Druid::RendAndTearDamage(1.5f, 20, false), 1.5f);
    CHECK_EQ(Druid::RendAndTearDamage(1.5f, 0, true), 1.5f);
}

TEST(DruidRendAndTear_HasItsRows)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Druid::RegisterRendAndTear(registry), uint32(3));
    CHECK_EQ(registry.Count(), std::size_t(3));

    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(registry.Find<DamageDoneHook>(5221) != NULL);
    CHECK(game.Find<DamageDoneHook>(5221) != NULL);
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(DamageDoneHook::Key), uint32(5221))));
    CHECK(registry.Find<DamageDoneHook>(6807) != NULL);
    CHECK(game.Find<DamageDoneHook>(6807) != NULL);
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(DamageDoneHook::Key), uint32(6807))));
    CHECK(registry.Find<CritChanceHook>(22568) != NULL);
    CHECK(game.Find<CritChanceHook>(22568) != NULL);
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(CritChanceHook::Key), uint32(22568))));
}
