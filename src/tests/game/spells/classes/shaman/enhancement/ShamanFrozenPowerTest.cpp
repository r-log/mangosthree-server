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

/// Tests of spells/classes/shaman/enhancement/FrozenPower.cpp: the one after-hit row it registers (Frost Shock), in the
/// game's table too, and the rule of the root: the distance at or beyond Freeze's 15 yards, rank 2 always, rank 1 on its
/// chance, none without the talent. Scenario 1713 records the root in play.

#include "support/TestHarness.h"
#include "spells/classes/shaman/enhancement/FrozenPower.h"
#include "spells/hooks/AfterHitHook.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "game/spells/classes/shaman/ShamanTestHelpers.h"

#include <cstddef>

using namespace ShamanTests;

TEST(ShamanFrozenPower_TheFileHoldsItsOneAfterHitRowInTheGame)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Shaman::RegisterFrozenPower(registry), uint32(1));
    CHECK_EQ(registry.Count(), std::size_t(1));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(AfterHitHook::Key), std::size_t(1));
    CHECK(registry.Find<AfterHitHook>(8056) != NULL);
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(game.Find<AfterHitHook>(8056) == registry.Find<AfterHitHook>(8056));
    // Freeze (63685) and the talent's ranks (63373, 63374) hold no row of the file.
    for (uint32 spellId : { 63685u, 63373u, 63374u })
    {
        CHECK(registry.Find<AfterHitHook>(spellId) == NULL);
    }
}

TEST(ShamanFrozenPower_ARankTwoShockFromAfarAlwaysRoots)
{
    CHECK(Shaman::FrozenPowerRoots(15.0f, 15, false, true, 0, 50));
    CHECK(Shaman::FrozenPowerRoots(15.0f, 15, false, true, 99, 50));
    CHECK(Shaman::FrozenPowerRoots(30.0f, 15, true, true, 99, 50));
}

TEST(ShamanFrozenPower_ARankOneShockFromAfarRootsOnItsChance)
{
    CHECK(Shaman::FrozenPowerRoots(20.0f, 15, true, false, 0, 50));
    CHECK(Shaman::FrozenPowerRoots(20.0f, 15, true, false, 49, 50));
    CHECK(!Shaman::FrozenPowerRoots(20.0f, 15, true, false, 50, 50));
    CHECK(!Shaman::FrozenPowerRoots(20.0f, 15, true, false, 99, 50));
}

TEST(ShamanFrozenPower_AShockFromNearOrWithNoTalentNeverRoots)
{
    // Under 15 yards: no root, whatever the rank and the roll.
    CHECK(!Shaman::FrozenPowerRoots(14.99f, 15, false, true, 0, 50));
    CHECK(!Shaman::FrozenPowerRoots(5.0f, 15, true, false, 0, 50));
    CHECK(!Shaman::FrozenPowerRoots(0.0f, 15, true, true, 0, 50));
    // No talent: no root at any distance.
    CHECK(!Shaman::FrozenPowerRoots(40.0f, 15, false, false, 0, 50));
    CHECK(!Shaman::FrozenPowerRoots(40.0f, 15, false, false, 0, 100));
}
