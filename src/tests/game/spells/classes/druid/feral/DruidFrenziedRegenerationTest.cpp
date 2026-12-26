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
#include "spells/classes/druid/feral/FrenziedRegeneration.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/hooks/AuraAmountHook.h"
#include "spells/hooks/AuraApplyHook.h"
#include "spells/hooks/PeriodicTickHook.h"
#include "support/SpellHandlerGolden.h"

#include <utility>

/**
 * @file DruidFrenziedRegenerationTest.cpp
 * @brief Frenzied Regeneration (spells/classes/druid/feral/FrenziedRegeneration.cpp): its rows and its two numbers.
 */

TEST(DruidFrenziedRegeneration_FiveRowsOfItAndTheRaidsShare)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Druid::RegisterFrenziedRegeneration(registry), uint32(5));
    CHECK_EQ(registry.Count(), std::size_t(5));
    for (uint32 hook : { uint32(AuraAmountHook::Key), uint32(AuraApplyHook::Key), uint32(PeriodicTickHook::Key) })
    {
        CHECK(SpellHandlerGolden::Holds(std::make_pair(hook, uint32(22842))));
    }
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AuraAmountHook::Key), uint32(105737))));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AuraApplyHook::Key), uint32(105737))));
}

TEST(DruidFrenziedRegeneration_APercentOfHealthHeHoldsDoesNotRaiseTheShareAgain)
{
    CHECK_EQ(Druid::AddedMaximumHealth(100000, 30, 1.0f), int32(30000));
    // a pool of 100000 under a bonus of 30%: 30000 flat become 39000, 30% of the 130000 he has
    CHECK_EQ(Druid::AddedMaximumHealth(130000, 30, 1.3f), int32(30000));
    CHECK_EQ(Druid::AddedMaximumHealth(110000, 30, 1.1f), int32(30000));
    CHECK_EQ(Druid::AddedMaximumHealth(100000, 30, 0.0f), int32(30000));
    CHECK_EQ(Druid::AddedMaximumHealth(100000, -5, 1.0f), int32(0));
}

TEST(DruidFrenziedRegeneration_EachRageHealsThreeTenthsOfAPercentUpToTenRage)
{
    CHECK_EQ(Druid::FrenziedHeal(130000, 100, 30), int32(3900));
    CHECK_EQ(Druid::FrenziedHeal(130000, 45, 30), int32(1755));
    CHECK_EQ(Druid::FrenziedHeal(130000, 0, 30), int32(0));
    CHECK_EQ(Druid::FrenziedHeal(130000, 1000, 30), int32(3900));
    // the product passes 32 bits and is not cut
    CHECK_EQ(Druid::FrenziedHeal(2000000000, 100, 30), int32(60000000));
}

TEST(DruidFrenziedRegeneration_HealthIsLiftedOnlyFromBelow)
{
    CHECK_EQ(Druid::HealthLiftedTo(10000, 130000, 30), uint32(39000));
    CHECK_EQ(Druid::HealthLiftedTo(50000, 130000, 30), uint32(50000));
    CHECK_EQ(Druid::HealthLiftedTo(1, 2000000000, 30), uint32(600000000));
}
