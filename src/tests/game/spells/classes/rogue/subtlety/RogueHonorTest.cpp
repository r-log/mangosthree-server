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

/// Tests of rogue/subtlety/HonorAmongThieves.cpp: its two rules, its rows at the proc hook, and the two engine rules it
/// needs: the raid pulse that stands for each rogue, and the point that shows no hidden enemy. Scenarios 2930 and 2931
/// read the talent in game.

#include "support/TestHarness.h"
#include "support/SpellHandlerGolden.h"
#include "spells/classes/rogue/subtlety/HonorAmongThieves.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/hooks/OnProcHook.h"
#include "spells/data/tables/DamageTables.h"
#include "spells/data/tables/StackingTables.h"

#include <cstddef>
#include <utility>

TEST(RogueHonor_TheGapIsFourSecondsLessTheRanksCut)
{
    CHECK_EQ(Rogue::HonorGapMs(0), uint32(4000));
    CHECK_EQ(Rogue::HonorGapMs(-1000), uint32(3000));
    CHECK_EQ(Rogue::HonorGapMs(-2000), uint32(2000));
    CHECK_EQ(Rogue::HonorGapMs(-5000), uint32(0));
}

TEST(RogueHonor_ThePointGoesToTheSelectionBeforeTheHolderOfHisPoints)
{
    CHECK(Rogue::HonorPointGoesTo(true, true) == Rogue::HonorTarget::Selection);
    CHECK(Rogue::HonorPointGoesTo(true, false) == Rogue::HonorTarget::Selection);
    CHECK(Rogue::HonorPointGoesTo(false, true) == Rogue::HonorTarget::PointHolder);
    CHECK(Rogue::HonorPointGoesTo(false, false) == Rogue::HonorTarget::None);
}

TEST(RogueHonor_TheFileHoldsARowForEachRankInTheGame)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Rogue::RegisterHonorAmongThieves(registry), uint32(3));
    CHECK_EQ(registry.Count(), std::size_t(3));
    uint32 const ranks[] = { 51698, 51700, 51701 };
    for (uint32 rank : ranks)
    {
        CHECK(registry.Find<OnProcHook>(rank) != NULL);
        CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(OnProcHook::Key), rank)));
    }
}

TEST(RogueHonor_TheDummyIsPulsedForEachRogueAndTheCritOnce)
{
    uint32 const ranks[] = { 51698, 51700, 51701 };
    for (uint32 rank : ranks)
    {
        CHECK(Spells::PulseStandsPerCaster(rank, EFFECT_INDEX_0));
        CHECK(!Spells::PulseStandsPerCaster(rank, EFFECT_INDEX_1));
    }
    CHECK(!Spells::PulseStandsPerCaster(24932, EFFECT_INDEX_0));    // Leader of the Pack
    CHECK(!Spells::PulseStandsPerCaster(24932, EFFECT_INDEX_1));
}

TEST(RogueHonor_ThePointBreaksNoStealthOfAHiddenEnemy)
{
    CHECK(Spells::IsUnnoticed(51699));
}
