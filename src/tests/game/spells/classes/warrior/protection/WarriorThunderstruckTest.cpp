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

/// Tests of warrior/protection/Thunderstruck.cpp: its two on-proc rows (Thunderstruck's ranks 80979 and 80980), in the
/// game's table and the golden too, and the rule they ask, Warrior::FirstOfCast on the holder's two script words: the
/// three hits of one Thunder Clap in one server update are one cast (the first goes on, the other two cannot trigger),
/// a Thunder Clap in a later update is first again, and a white swing is always first. Scenario 1974 records the
/// stacks of the buff after each Thunder Clap, the spend by Shockwave and the modifiers.

#include "support/TestHarness.h"
#include "support/SpellHandlerGolden.h"
#include "game/spells/classes/warrior/WarriorTestHelpers.h"
#include "spells/classes/warrior/protection/Thunderstruck.h"
#include "spells/classes/warrior/arms/ArmsShared.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/hooks/OnProcHook.h"

#include <cstddef>
#include <utility>

TEST(WarriorThunderstruck_TheFileHoldsOneOnProcRowForEachRankInTheGame)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Warrior::RegisterThunderstruck(registry), uint32(2));
    CHECK_EQ(registry.Count(), std::size_t(2));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(OnProcHook::Key), std::size_t(2));
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    for (uint32 rank : { Warrior::THUNDERSTRUCK_RANK_1, Warrior::THUNDERSTRUCK_RANK_2 })
    {
        CHECK(registry.Find<OnProcHook>(rank) != NULL);
        CHECK(game.Find<OnProcHook>(rank) == registry.Find<OnProcHook>(rank));
        CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(OnProcHook::Key), rank)));
    }
    CHECK_EQ(Warrior::THUNDERSTRUCK_RANK_1, uint32(80979));
    CHECK_EQ(Warrior::THUNDERSTRUCK_RANK_2, uint32(80980));
}

TEST(WarriorThunderstruck_ThreeHitsOfOneThunderClapInOneUpdateAreOneProc)
{
    int32 spell = 0;
    int32 update = 0;
    uint32 const clap = 6343;
    // the three Camels of one clap, all in the update 5000: the first goes on, the others cannot trigger
    CHECK(Warrior::FirstOfCast(spell, update, Warrior::CastKeyOf(clap), 5000));
    CHECK(!Warrior::FirstOfCast(spell, update, Warrior::CastKeyOf(clap), 5000));
    CHECK(!Warrior::FirstOfCast(spell, update, Warrior::CastKeyOf(clap), 5000));
    // the next clap, in a later update, is first again, with its own two later hits
    CHECK(Warrior::FirstOfCast(spell, update, Warrior::CastKeyOf(clap), 7500));
    CHECK(!Warrior::FirstOfCast(spell, update, Warrior::CastKeyOf(clap), 7500));
    CHECK(!Warrior::FirstOfCast(spell, update, Warrior::CastKeyOf(clap), 7500));
    // a white swing keeps nothing and is always first
    CHECK(Warrior::FirstOfCast(spell, update, 0, 7500));
    CHECK(Warrior::FirstOfCast(spell, update, 0, 7500));
}
