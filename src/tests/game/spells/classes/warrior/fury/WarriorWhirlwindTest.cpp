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

/// Tests of warrior/fury/Whirlwind.cpp: the one row it registers at the after-cast hook of Whirlwind (1680), in the
/// game's table too, and the cut it gives: the third effect's seconds in milliseconds at four enemies hit by the main
/// hand or more, none below. Scenario 1848 records the cooldown with four Camels and with three.

#include "support/TestHarness.h"
#include "support/SpellHandlerGolden.h"
#include "game/spells/classes/warrior/WarriorTestHelpers.h"
#include "spells/classes/warrior/fury/Whirlwind.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/hooks/AfterCastHook.h"

#include <cstddef>
#include <utility>

TEST(WarriorWhirlwind_TheFileHoldsOneAfterCastRowForWhirlwindInTheGame)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Warrior::RegisterWhirlwind(registry), uint32(1));
    CHECK_EQ(registry.Count(), std::size_t(1));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(AfterCastHook::Key), std::size_t(1));
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(registry.Find<AfterCastHook>(Warrior::WHIRLWIND) != NULL);
    CHECK(game.Find<AfterCastHook>(Warrior::WHIRLWIND) == registry.Find<AfterCastHook>(Warrior::WHIRLWIND));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AfterCastHook::Key), Warrior::WHIRLWIND)));
    CHECK_EQ(Warrior::WHIRLWIND, uint32(1680));

    // the off-hand hit (44949) holds no row
    CHECK(registry.Find<AfterCastHook>(44949) == NULL);
}

TEST(WarriorWhirlwind_TheCutIsTheEffectsSecondsAtFourEnemiesOrMore)
{
    CHECK_EQ(Warrior::WHIRLWIND_CUT_TARGETS, uint32(4));
    // the data's 6 seconds
    CHECK_EQ(Warrior::WhirlwindCut(6, 4), uint32(6000));
    CHECK_EQ(Warrior::WhirlwindCut(6, 5), uint32(6000));
    CHECK_EQ(Warrior::WhirlwindCut(6, 12), uint32(6000));
    // three enemies or fewer cut nothing
    CHECK_EQ(Warrior::WhirlwindCut(6, 3), uint32(0));
    CHECK_EQ(Warrior::WhirlwindCut(6, 1), uint32(0));
    CHECK_EQ(Warrior::WhirlwindCut(6, 0), uint32(0));
    // a value of no seconds, or below, cuts nothing
    CHECK_EQ(Warrior::WhirlwindCut(0, 4), uint32(0));
    CHECK_EQ(Warrior::WhirlwindCut(-6, 4), uint32(0));
}
