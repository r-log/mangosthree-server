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

/// Tests of warrior/arms/SecondWind.cpp: the rows (an on-proc row on each of the two ranks and on the creature's aura
/// 42770, an amount row on each of the two buffs, in the game's table and the golden too), the rank-to-buff pairs of the texts, the stun-or-root gate
/// and the tick of the heal. Scenario 1875 records the proc and the heal.

#include "support/TestHarness.h"
#include "support/SpellHandlerGolden.h"
#include "game/spells/classes/warrior/WarriorTestHelpers.h"
#include "spells/classes/warrior/arms/SecondWind.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/hooks/AuraAmountHook.h"
#include "spells/hooks/OnProcHook.h"

#include <cstddef>
#include <utility>

TEST(WarriorSecondWind_TheFileHoldsAnOnProcRowForEachRankAndAnAmountRowForEachBuff)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Warrior::RegisterSecondWind(registry), uint32(5));
    CHECK_EQ(registry.Count(), std::size_t(5));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(OnProcHook::Key), std::size_t(3));
    CHECK_EQ(registry.CountAt(AuraAmountHook::Key), std::size_t(2));
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    for (uint32 rank : { 29834u, 29838u, 42770u })
    {
        CHECK(registry.Find<OnProcHook>(rank) != NULL);
        CHECK(game.Find<OnProcHook>(rank) == registry.Find<OnProcHook>(rank));
        CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(OnProcHook::Key), rank)));
    }
    for (uint32 buff : { 29841u, 29842u })
    {
        CHECK(registry.Find<AuraAmountHook>(buff) != NULL);
        CHECK(game.Find<AuraAmountHook>(buff) == registry.Find<AuraAmountHook>(buff));
        CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AuraAmountHook::Key), buff)));
    }

    // A rank holds no amount row and a buff no on-proc row.
    CHECK(registry.Find<AuraAmountHook>(29834) == NULL);
    CHECK(registry.Find<OnProcHook>(29841) == NULL);

    // 42771, the heal 42770 casts, is a percent heal (OBS_MOD_HEALTH): no amount row
    CHECK(registry.Find<AuraAmountHook>(42771) == NULL);
    CHECK(registry.Find<OnProcHook>(42771) == NULL);
}

TEST(WarriorSecondWind_TheRanksCastTheBuffsTheTextsName)
{
    CHECK_EQ(Warrior::SecondWindBuff(29834), uint32(29841));
    CHECK_EQ(Warrior::SecondWindBuff(29838), uint32(29842));
    CHECK_EQ(Warrior::SecondWindBuff(42770), uint32(42771));
    for (uint32 other : { 0u, 29841u, 29842u, 42771u, 12345u })
    {
        CHECK_EQ(Warrior::SecondWindBuff(other), uint32(0));
    }
}

TEST(WarriorSecondWind_OnlyAStunOrARootAnswers)
{
    uint32 const stun = 1u << (MECHANIC_STUN - 1);
    uint32 const root = 1u << (MECHANIC_ROOT - 1);
    uint32 const snare = 1u << (MECHANIC_SNARE - 1);
    uint32 const fear = 1u << (MECHANIC_FEAR - 1);
    CHECK(Warrior::SecondWindAnswers(stun));
    CHECK(Warrior::SecondWindAnswers(root));
    CHECK(Warrior::SecondWindAnswers(stun | snare));
    CHECK(Warrior::SecondWindAnswers(root | fear));
    CHECK(!Warrior::SecondWindAnswers(0));
    CHECK(!Warrior::SecondWindAnswers(snare));
    CHECK(!Warrior::SecondWindAnswers(snare | fear));
}

TEST(WarriorSecondWind_ATickIsThePercentOfTheMaximumHealthOverTheTicks)
{
    // 150000 health, five ticks (10000 ms every 2000 ms): rank 2's 5% is 1% a tick, rank 1's 2% is 0.4%
    CHECK_EQ(Warrior::SecondWindTick(150000, 5, 5), int32(1500));
    CHECK_EQ(Warrior::SecondWindTick(150000, 2, 5), int32(600));
    // the fraction is cut off
    CHECK_EQ(Warrior::SecondWindTick(1000003, 5, 5), int32(10000));
    CHECK_EQ(Warrior::SecondWindTick(99, 2, 5), int32(0));
    // no health, no percent and no ticks heal nothing; the largest health does not wrap
    CHECK_EQ(Warrior::SecondWindTick(0, 5, 5), int32(0));
    CHECK_EQ(Warrior::SecondWindTick(150000, 0, 5), int32(0));
    CHECK_EQ(Warrior::SecondWindTick(150000, -5, 5), int32(0));
    CHECK_EQ(Warrior::SecondWindTick(150000, 5, 0), int32(0));
    CHECK_EQ(Warrior::SecondWindTick(4294967295u, 5, 5), int32(42949672));
}
