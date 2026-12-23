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

/// Tests of warrior/fury/BloodCraze.cpp: the three rows it registers at the periodic-tick hook of Blood Craze's buffs
/// (16488, 16490 and 16491, one a rank), in the game's table and the golden too, and the tick of the heal: half of the
/// first effect's percent of his maximum health over the buff's ticks. Scenario 1903 records the ticks with and without
/// Field Dressing.

#include "support/TestHarness.h"
#include "support/SpellHandlerGolden.h"
#include "game/spells/classes/warrior/WarriorTestHelpers.h"
#include "spells/classes/warrior/fury/BloodCraze.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/hooks/OnProcHook.h"
#include "spells/hooks/PeriodicTickHook.h"

#include <cstddef>
#include <utility>

TEST(WarriorBloodCraze_TheFileHoldsATickRowOnEachRanksBuff)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Warrior::RegisterBloodCraze(registry), uint32(3));
    CHECK_EQ(registry.Count(), std::size_t(3));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(PeriodicTickHook::Key), std::size_t(3));
    for (uint32 buff : { Warrior::BLOOD_CRAZE_BUFF_RANK_1, Warrior::BLOOD_CRAZE_BUFF_RANK_2,
                         Warrior::BLOOD_CRAZE_BUFF })
    {
        CHECK(registry.Find<PeriodicTickHook>(buff) != NULL);
        CHECK(SpellHandlerRegistry::Game().Find<PeriodicTickHook>(buff) == registry.Find<PeriodicTickHook>(buff));
        CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(PeriodicTickHook::Key), buff)));
    }

    // The talent ranks that hold the proc (16487, 16489, 16492) carry no row: the proc is the engine's
    for (uint32 rank : { 16487u, 16489u, 16492u })
    {
        CHECK(registry.Find<PeriodicTickHook>(rank) == NULL);
        CHECK(registry.Find<OnProcHook>(rank) == NULL);
    }
}

TEST(WarriorBloodCraze_ATickIsHalfThePercentOfTheMaximumHealthOverTheTicks)
{
    // 150000 health, the effect's 6 over five ticks: 3% in all, 0.6% a tick, 900
    CHECK_EQ(Warrior::BloodCrazeTick(150000, 6, 5), int32(900));
    // the fraction is cut off
    CHECK_EQ(Warrior::BloodCrazeTick(1000003, 6, 5), int32(6000));
    CHECK_EQ(Warrior::BloodCrazeTick(99, 6, 5), int32(0));
    // the three ranks' texts (patch 4.0.3a: 1, 2 and 3% of the maximum health): the buffs' first effects hold 2
    // (16488), 4 (16490) and 6 (16491)
    CHECK_EQ(Warrior::BloodCrazeTick(150000, 2, 5), int32(300));
    CHECK_EQ(Warrior::BloodCrazeTick(150000, 4, 5), int32(600));
    CHECK_EQ(Warrior::BloodCrazeTick(150000, 6, 5), int32(900));
    // no health, no percent and no ticks heal nothing; the largest health does not wrap
    CHECK_EQ(Warrior::BloodCrazeTick(0, 6, 5), int32(0));
    CHECK_EQ(Warrior::BloodCrazeTick(150000, 0, 5), int32(0));
    CHECK_EQ(Warrior::BloodCrazeTick(150000, -6, 5), int32(0));
    CHECK_EQ(Warrior::BloodCrazeTick(150000, 6, 0), int32(0));
    CHECK_EQ(Warrior::BloodCrazeTick(4294967295u, 6, 5), int32(25769803));
}
