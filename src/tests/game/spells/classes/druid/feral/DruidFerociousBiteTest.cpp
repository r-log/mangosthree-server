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
#include "spells/classes/druid/feral/FerociousBite.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/hooks/AfterCastHook.h"
#include "spells/hooks/EffectValueHook.h"
#include "support/SpellHandlerGolden.h"

#include <utility>

/**
 * @file DruidFerociousBiteTest.cpp
 * @brief Ferocious Bite (spells/classes/druid/feral/FerociousBite.cpp): its leaves and its rows.
 */

TEST(DruidFerociousBite_AttackPowerGrowsWithTheComboPoints)
{
    CHECK_EQ(Druid::BiteAttackPowerPart(10000.0f, 0), 0);
    CHECK_EQ(Druid::BiteAttackPowerPart(10000.0f, 1), 1090);
    CHECK_EQ(Druid::BiteAttackPowerPart(10000.0f, 5), 5450);
}

TEST(DruidFerociousBite_ExtraEnergyGrowsTheBiteUpToDouble)
{
    CHECK_EQ(Druid::BiteWithExtraEnergy(8707, 0, 25), 8707);
    CHECK_EQ(Druid::BiteWithExtraEnergy(8707, 10, 25), 12190);
    CHECK_EQ(Druid::BiteWithExtraEnergy(8707, 25, 25), 17414);
    CHECK_EQ(Druid::BiteWithExtraEnergy(8707, 40, 25), 17414);
    CHECK_EQ(Druid::BiteWithExtraEnergy(8707, 10, 0), 8707);
}

TEST(DruidFerociousBite_TheGlyphHealsForWholeStepsOfEnergy)
{
    CHECK_EQ(Druid::BiteHealPercent(25, 1, 10), 2);
    CHECK_EQ(Druid::BiteHealPercent(49, 1, 10), 4);
    CHECK_EQ(Druid::BiteHealPercent(50, 1, 10), 5);
    CHECK_EQ(Druid::BiteHealPercent(9, 1, 10), 0);
    CHECK_EQ(Druid::BiteHealPercent(50, 1, 0), 0);
}

TEST(DruidFerociousBite_HasItsRows)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Druid::RegisterFerociousBite(registry), uint32(2));
    CHECK_EQ(registry.Count(), std::size_t(2));

    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(registry.Find<EffectValueHook>(22568) != NULL);
    CHECK(registry.Find<AfterCastHook>(22568) != NULL);
    CHECK(game.Find<EffectValueHook>(22568) != NULL);
    CHECK(game.Find<AfterCastHook>(22568) != NULL);
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(EffectValueHook::Key), uint32(22568))));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AfterCastHook::Key), uint32(22568))));
}
