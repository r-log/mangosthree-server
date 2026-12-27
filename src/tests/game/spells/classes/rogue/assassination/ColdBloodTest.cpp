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

/**
 * @file ColdBloodTest.cpp
 * @brief Cold Blood and Deadly Momentum (spells/classes/rogue/assassination/ColdBlood.cpp): what uses them up, their
 * rows, and Mutilate's two hands following its one roll.
 */

#include "support/TestHarness.h"
#include "spells/classes/rogue/assassination/ColdBlood.h"
#include "spells/data/tables/TargetingTables.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/hooks/AfterCastHook.h"
#include "spells/hooks/CheckProcHook.h"
#include "support/SpellHandlerGolden.h"

#include <utility>

namespace
{
    int Use(bool ability, bool onList, bool mutilateHand, bool flies, bool castEnd)
    {
        return int(Rogue::NextCritUsedBy(ability, onList, mutilateHand, flies, castEnd));
    }

    int const KEEP = int(Rogue::NextCritUse::Keep);
    int const SPEND = int(Rogue::NextCritUse::Spend);
    int const ENGINE = int(Rogue::NextCritUse::EngineDecides);
}

TEST(RogueColdBlood_WhatUsesTheNextCritUp)
{
    CHECK_EQ(Use(false, false, false, false, false), KEEP);     // a white swing
    CHECK_EQ(Use(true, false, false, false, false), KEEP);      // an item or a spell off the list
    CHECK_EQ(Use(true, false, false, true, true), KEEP);
    CHECK_EQ(Use(true, true, true, false, true), KEEP);         // a hand of Mutilate
    CHECK_EQ(Use(true, true, true, false, false), KEEP);
    CHECK_EQ(Use(true, true, false, true, true), ENGINE);       // a thrown ability
    CHECK_EQ(Use(true, true, false, true, false), KEEP);
    CHECK_EQ(Use(true, true, false, false, true), KEEP);
    CHECK_EQ(Use(true, true, false, false, false), SPEND);      // a strike that landed
}

TEST(RogueColdBlood_TheFileHoldsItsRowsInTheGameAndTheGolden)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Rogue::RegisterColdBlood(registry), uint32(3));
    CHECK_EQ(registry.Count(), std::size_t(3));

    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    for (uint32 buff : { uint32(14177), uint32(84590) })
    {
        CHECK(registry.Find<CheckProcHook>(buff) != NULL);
        CHECK(game.Find<CheckProcHook>(buff) == registry.Find<CheckProcHook>(buff));
        CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(CheckProcHook::Key), buff)));
    }
    CHECK(registry.Find<AfterCastHook>(1329) != NULL);
    CHECK(game.Find<AfterCastHook>(1329) == registry.Find<AfterCastHook>(1329));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AfterCastHook::Key), uint32(1329))));
}

TEST(RogueColdBlood_MutilatesHandsFollowItsOneRoll)
{
    CHECK(Spells::FollowsItsTrigger(5374));
    CHECK(Spells::FollowsItsTrigger(27576));
    CHECK(Spells::FollowsItsTrigger(5940));
    CHECK(!Spells::FollowsItsTrigger(1329));
}
