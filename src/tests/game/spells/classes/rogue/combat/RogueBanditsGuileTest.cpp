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

/// Tests of rogue/combat/BanditsGuile.cpp: its rows at the proc hooks of the talent's ranks and the after-cast hook of
/// Redirect, and how the successes add up and run out. Scenarios 2997 to 2999 read the damage and the auras in game.

#include "support/TestHarness.h"
#include "support/SpellHandlerGolden.h"
#include "spells/classes/rogue/combat/BanditsGuile.h"
#include "spells/data/tables/AuraRuleTables.h"
#include "spells/hooks/AuraRemoveHook.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/hooks/AfterCastHook.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/OnProcHook.h"

#include <cstddef>
#include <utility>

namespace
{
    Rogue::Insight InsightOf(uint32 successes, uint32 renewedAt, uint32 target)
    {
        Rogue::Insight insight;
        insight.successes = successes;
        insight.renewedAt = renewedAt;
        insight.target = target;
        return insight;
    }
}

TEST(RogueBanditsGuile_ItsBuffsAreNeverSaved)
{
    for (uint32 insight : Rogue::INSIGHTS)
    {
        CHECK(Spells::HolderIsNeverSaved(insight));
    }
}

TEST(RogueBanditsGuile_TheFileHoldsItsProcRowsAndTheRedirectRow)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Rogue::RegisterBanditsGuile(registry), uint32(10));
    CHECK_EQ(registry.Count(), std::size_t(10));
    for (uint32 rank : { 84652u, 84653u, 84654u })
    {
        CHECK(registry.Find<CheckProcHook>(rank) != NULL);
        CHECK(registry.Find<OnProcHook>(rank) != NULL);
        CHECK(registry.Find<AuraRemoveHook>(rank) != NULL);
        CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AuraRemoveHook::Key), rank)));
        CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(CheckProcHook::Key), rank)));
        CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(OnProcHook::Key), rank)));
    }
    CHECK(registry.Find<AfterCastHook>(73981) != NULL);
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AfterCastHook::Key), uint32(73981))));
}

TEST(RogueBanditsGuile_EachSuccessAddsOneAndRenewsUntilTwelve)
{
    Rogue::Insight insight;
    for (uint32 n = 1; n <= 12; ++n)
    {
        insight = Rogue::AfterSuccess(insight, 7, 1000 * n);
        CHECK_EQ(insight.successes, n);
        CHECK_EQ(insight.renewedAt, 1000 * n);
        CHECK_EQ(insight.target, uint32(7));
    }
    Rogue::Insight const top = Rogue::AfterSuccess(insight, 7, 13000);
    CHECK_EQ(top.successes, uint32(12));
    CHECK_EQ(top.renewedAt, uint32(12000));          // the top level runs out
}

TEST(RogueBanditsGuile_AnotherTargetOrTheTimeGoneStartsOver)
{
    Rogue::Insight const insight = InsightOf(8, 1000, 7);
    CHECK_EQ(Rogue::AfterSuccess(insight, 9, 2000).successes, uint32(1));
    CHECK_EQ(Rogue::AfterSuccess(insight, 9, 2000).target, uint32(9));
    CHECK_EQ(Rogue::AfterSuccess(insight, 7, 15999).successes, uint32(9));
    CHECK_EQ(Rogue::AfterSuccess(insight, 7, 16000).successes, uint32(1));
    CHECK_EQ(Rogue::AfterSuccess(InsightOf(12, 1000, 7), 7, 16000).successes, uint32(1));
}

TEST(RogueBanditsGuile_TheTimeLeftAndTheLevel)
{
    CHECK_EQ(Rogue::InsightLeft(Rogue::Insight(), 0), uint32(0));
    CHECK_EQ(Rogue::InsightLeft(InsightOf(1, 1000, 7), 1000), Rogue::INSIGHT_MS);
    CHECK_EQ(Rogue::InsightLeft(InsightOf(1, 1000, 7), 15999), uint32(1));
    CHECK_EQ(Rogue::InsightLeft(InsightOf(1, 1000, 7), 16000), uint32(0));
    CHECK_EQ(Rogue::InsightLevel(InsightOf(3, 0, 7), 1), uint32(0));
    CHECK_EQ(Rogue::InsightLevel(InsightOf(4, 0, 7), 1), uint32(1));
    CHECK_EQ(Rogue::InsightLevel(InsightOf(8, 0, 7), 1), uint32(2));
    CHECK_EQ(Rogue::InsightLevel(InsightOf(12, 0, 7), 1), uint32(3));
    CHECK_EQ(Rogue::InsightLevel(InsightOf(12, 0, 7), 15000), uint32(0));
}

TEST(RogueBanditsGuile_TheTimeHoldsAcrossTheClocksWrap)
{
    Rogue::Insight const insight = InsightOf(4, 0xFFFFFF00u, 7);
    CHECK_EQ(Rogue::InsightLeft(insight, 0x100u), Rogue::INSIGHT_MS - 0x200u);
    CHECK_EQ(Rogue::AfterSuccess(insight, 7, 0x100u).successes, uint32(5));
}

TEST(RogueBanditsGuile_TheKeyFoldsTheHighHalfIn)
{
    CHECK_EQ(Rogue::TargetKey(42), uint32(42));
    CHECK(Rogue::TargetKey(42) != Rogue::TargetKey(0xF13000000000002AULL));
}
