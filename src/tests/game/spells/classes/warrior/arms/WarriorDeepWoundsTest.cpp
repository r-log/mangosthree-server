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

/// Tests of warrior/arms/DeepWounds.cpp: the three on-proc rows (one per rank) and the bleed's removal row, in the
/// game's table and the golden too, the percents the 15595 texts give, the tick a known weapon average gives at each
/// rank and the tick of 0 that no level 85 staging reaches (a share below six points a bleed). Scenarios 1871 to 1873
/// record the bleed cast.

#include "support/TestHarness.h"
#include "support/SpellHandlerGolden.h"
#include "game/spells/classes/warrior/WarriorTestHelpers.h"
#include "spells/classes/warrior/arms/DeepWounds.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/hooks/AuraRemoveHook.h"
#include "spells/hooks/OnProcHook.h"

#include <cstddef>
#include <utility>

TEST(WarriorDeepWounds_TheFileHoldsOneOnProcRowForEachRankAndTheBleedsRemovalRowInTheGame)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Warrior::RegisterDeepWounds(registry), uint32(4));
    CHECK_EQ(registry.Count(), std::size_t(4));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(OnProcHook::Key), std::size_t(3));
    CHECK_EQ(registry.CountAt(AuraRemoveHook::Key), std::size_t(1));
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    for (uint32 rank : { 12834u, 12849u, 12867u })
    {
        CHECK(registry.Find<OnProcHook>(rank) != NULL);
        CHECK(game.Find<OnProcHook>(rank) == registry.Find<OnProcHook>(rank));
        CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(OnProcHook::Key), rank)));
    }
    CHECK_EQ(Warrior::DEEP_WOUNDS_BLEED, uint32(12721));
    CHECK(registry.Find<AuraRemoveHook>(Warrior::DEEP_WOUNDS_BLEED) != NULL);
    CHECK(game.Find<AuraRemoveHook>(Warrior::DEEP_WOUNDS_BLEED) == registry.Find<AuraRemoveHook>(Warrior::DEEP_WOUNDS_BLEED));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AuraRemoveHook::Key), Warrior::DEEP_WOUNDS_BLEED)));

    // The bleed and the talents' trigger spells hold no row of this file.
    for (uint32 other : { 12721u, 12162u, 12850u, 12868u })
    {
        CHECK(registry.Find<OnProcHook>(other) == NULL);
    }
}

TEST(WarriorDeepWounds_ThePercentsAreTheTextsOfTheThreeRanks)
{
    CHECK_EQ(Warrior::DeepWoundsPercent(12834), uint32(16));
    CHECK_EQ(Warrior::DeepWoundsPercent(12849), uint32(32));
    CHECK_EQ(Warrior::DeepWoundsPercent(12867), uint32(48));
    for (uint32 other : { 0u, 12721u, 12162u, 12850u, 12868u, 12345u })
    {
        CHECK_EQ(Warrior::DeepWoundsPercent(other), uint32(0));
    }
}

TEST(WarriorDeepWounds_TheTickIsTheRanksShareOfTheAverageOverTheTicks)
{
    // an average of 1000 over 6 ticks: 160 / 6, 320 / 6 and 480 / 6, the fraction cut off
    CHECK_EQ(Warrior::DeepWoundsTick(1000.0f, 12834, 6), int32(26));
    CHECK_EQ(Warrior::DeepWoundsTick(1000.0f, 12849, 6), int32(53));
    CHECK_EQ(Warrior::DeepWoundsTick(1000.0f, 12867, 6), int32(80));
    // rank 3 is 0.08 of the average a tick: 0.48 x 2500 / 6 = 200
    CHECK_EQ(Warrior::DeepWoundsTick(2500.0f, 12867, 6), int32(200));
    // an unknown rank and a bleed with no ticks bleed nothing
    CHECK_EQ(Warrior::DeepWoundsTick(1000.0f, 12721, 6), int32(0));
    CHECK_EQ(Warrior::DeepWoundsTick(1000.0f, 12867, 0), int32(0));
}

TEST(WarriorDeepWounds_AShareBelowSixPointsABleedIsZero)
{
    // 0.48 x 12 = 5.76 over 6 ticks is less than 1 a tick: nothing casts (DW-5)
    CHECK_EQ(Warrior::DeepWoundsTick(12.0f, 12867, 6), int32(0));
    CHECK_EQ(Warrior::DeepWoundsTick(0.0f, 12867, 6), int32(0));
    // 0.48 x 13 = 6.24 over 6 ticks is 1
    CHECK_EQ(Warrior::DeepWoundsTick(13.0f, 12867, 6), int32(1));
}
