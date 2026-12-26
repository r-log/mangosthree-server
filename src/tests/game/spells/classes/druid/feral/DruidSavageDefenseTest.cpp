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
#include "spells/classes/druid/feral/SavageDefense.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/hooks/OnProcHook.h"
#include "support/SpellHandlerGolden.h"

#include <utility>

/**
 * @file DruidSavageDefenseTest.cpp
 * @brief Savage Defense (spells/classes/druid/feral/SavageDefense.cpp): its rows, its amount and
 * chance, and when a shield replaces another.
 */

TEST(DruidSavageDefense_OneRowOfThePassive)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Druid::RegisterSavageDefense(registry), uint32(1));
    CHECK_EQ(registry.Count(), std::size_t(1));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(OnProcHook::Key), uint32(62600))));
}

TEST(DruidSavageDefense_AShieldReplacesARestNoLargerThanItself)
{
    CHECK(Druid::ReplacesShield(3500, 0));
    CHECK(Druid::ReplacesShield(3500, 3500));
    CHECK(Druid::ReplacesShield(3500, 1750));
    CHECK(!Druid::ReplacesShield(1750, 3500));
}

TEST(DruidSavageDefense_TheShieldIsAShareOfAttackPowerRaisedByTheMastery)
{
    CHECK_EQ(Druid::SavageDefenseAbsorb(10000.0f, 35, 32.0f), int32(4620));
    CHECK_EQ(Druid::SavageDefenseAbsorb(10000.0f, 35, 0.0f), int32(3500));
    CHECK_EQ(Druid::SavageDefenseAbsorb(-100.0f, 35, 32.0f), int32(0));
}

TEST(DruidSavageDefense_TheSetsChanceIsForAMangleWhilePulverizeIsUp)
{
    CHECK_EQ(Druid::SavageDefenseChance(50, true, true, 100), int32(100));
    CHECK_EQ(Druid::SavageDefenseChance(50, false, true, 100), int32(50));
    CHECK_EQ(Druid::SavageDefenseChance(50, true, false, 100), int32(50));
    CHECK_EQ(Druid::SavageDefenseChance(50, true, true, 0), int32(50));
}
