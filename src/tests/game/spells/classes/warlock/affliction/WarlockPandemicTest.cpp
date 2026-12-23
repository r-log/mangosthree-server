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

/// Tests of the leaves of the warlock's pandemic (affliction/Pandemic.cpp).

#include "support/TestHarness.h"
#include "spells/classes/warlock/affliction/DrainSoul.h"
#include "spells/classes/warlock/affliction/Pandemic.h"
#include "game/spells/classes/warlock/WarlockTestHelpers.h"

using namespace WarlockTests;

TEST(WarlockRefreshes_PandemicsChanceIsTheHighestRankKnownsFirstEffect)
{
    // 85099 and 85100 hold a dummy effect of 50 and 100.
    StoreRefreshTalents();
    CHECK_EQ(Warlock::PandemicChance(false, true), int32(50));
    CHECK_EQ(Warlock::PandemicChance(true, false), int32(100));
    CHECK_EQ(Warlock::PandemicChance(true, true), int32(100));
    CHECK_EQ(Warlock::PandemicChance(false, false), int32(0));

    // A warlock whose spell book holds neither (a bare creature knows none): 0.
    BareCreature warlock;
    CHECK(!warlock.HasSpell(PANDEMIC_RANK_1));
    CHECK(!warlock.HasSpell(PANDEMIC_RANK_2));
    CHECK_EQ(Warlock::PandemicChanceOf(warlock), int32(0));
}

TEST(WarlockRefreshes_PandemicRefreshesBelowTheThirdEffectsPercentAndNotAtIt)
{
    // The text reads "below 25% health": 2,499 of 10,000 is below, 2,500 is not, whatever a tick that doubles reads.
    CHECK(Warlock::PandemicBelow(2499, 10000, 25));
    CHECK(!Warlock::PandemicBelow(2500, 10000, 25));
    CHECK(!Warlock::PandemicBelow(2501, 10000, 25));
    CHECK(Warlock::PandemicBelow(24, 100, 25));
    CHECK(!Warlock::PandemicBelow(25, 100, 25));
    CHECK(Warlock::PandemicBelow(0, 100, 25));
    CHECK(!Warlock::PandemicBelow(100, 100, 25));

    // Drain Soul's own double damage reads the same percent "at or below": the one health the two disagree on.
    CHECK_EQ(Warlock::DrainSoulExecuteFactor(2500, 10000, 25), uint32(2));
    CHECK(!Warlock::PandemicBelow(2500, 10000, 25));

    // A maximum of 0 and a percent of 0 or less: never.
    CHECK(!Warlock::PandemicBelow(0, 0, 25));
    CHECK(!Warlock::PandemicBelow(0, 100, 0));
    CHECK(!Warlock::PandemicBelow(0, 100, -25));

    // Large health: the products are held in 64 bits.
    CHECK(Warlock::PandemicBelow(1000000000u, 4000000000u, 25) == false);
    CHECK(Warlock::PandemicBelow(999999999u, 4000000000u, 25));
}
