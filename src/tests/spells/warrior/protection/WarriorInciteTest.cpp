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

/// Tests of warrior/protection/Incite.cpp: the three on-proc rows (one on each rank, in the game's table and the golden
/// too), the word the row keeps (the end of the last buff, never 0) and the guaranteed-critical rule: a word whose time
/// is not reached while he holds no 86627 is the guaranteed critical (the proc fails); a word past its time, a cleared
/// word and a held buff are not. Scenario 1905 records the guaranteed critical on the engine's path.

#include "TestHarness.h"
#include "SpellHandlerGolden.h"
#include "spells/warrior/WarriorTestHelpers.h"
#include "spells/classes/warrior/protection/Incite.h"
#include "spells/handlers/SpellHandlerRegistry.h"

#include <cstddef>
#include <utility>

TEST(WarriorIncite_TheFileHoldsAnOnProcRowOnEachRank)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Warrior::RegisterIncite(registry), uint32(3));
    CHECK_EQ(registry.Count(), std::size_t(3));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(OnProcHook::Key), std::size_t(3));
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    for (uint32 rank : { Warrior::INCITE_RANK_1, Warrior::INCITE_RANK_2, Warrior::INCITE_RANK_3 })
    {
        CHECK(registry.Find<OnProcHook>(rank) != NULL);
        CHECK(game.Find<OnProcHook>(rank) == registry.Find<OnProcHook>(rank));
        CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(OnProcHook::Key), rank)));
    }

    // the buff itself carries no row
    CHECK(registry.Find<OnProcHook>(Warrior::INCITE_BUFF) == NULL);
}

TEST(WarriorIncite_TheWordIsTheEndOfTheBuffAndNeverZero)
{
    CHECK_EQ(Warrior::InciteWord(1000, 10000), int32(11000));
    CHECK_EQ(Warrior::InciteWord(0, 10000), int32(10000));
    // a buff of no duration ends now: the word stays set
    CHECK_EQ(Warrior::InciteWord(1000, 0), int32(1000));
    CHECK_EQ(Warrior::InciteWord(1000, -1), int32(1000));
    // the one moment that would read as no word is moved by a millisecond
    CHECK_EQ(Warrior::InciteWord(4294957296u, 10000), int32(1));
    // the clock wraps
    CHECK_EQ(Warrior::InciteWord(4294967295u, 10000), int32(9999));
}

TEST(WarriorIncite_ACriticalInTimeWithNoBuffIsTheGuaranteedOne)
{
    int32 const word = Warrior::InciteWord(1000, 10000);

    // inside the ten seconds, no 86627 held: the guaranteed critical
    CHECK(Warrior::InciteIsGuaranteed(word, 1001, false));
    CHECK(Warrior::InciteIsGuaranteed(word, 5000, false));
    CHECK(Warrior::InciteIsGuaranteed(word, 10999, false));

    // at and past the end the buff has run out unspent: a natural critical
    CHECK(!Warrior::InciteIsGuaranteed(word, 11000, false));
    CHECK(!Warrior::InciteIsGuaranteed(word, 20000, false));

    // 86627 still held (a critical that did not spend its charge): not the guaranteed one
    CHECK(!Warrior::InciteIsGuaranteed(word, 5000, true));

    // the word of a holder that let no buff through, or that was cleared
    CHECK(!Warrior::InciteIsGuaranteed(0, 5000, false));
}

TEST(WarriorIncite_TheGuaranteedRuleHoldsAcrossTheClockWrap)
{
    int32 const word = Warrior::InciteWord(4294967295u, 10000);
    CHECK(Warrior::InciteIsGuaranteed(word, 4294967295u, false));
    CHECK(Warrior::InciteIsGuaranteed(word, 5000, false));
    CHECK(!Warrior::InciteIsGuaranteed(word, 10000, false));
    CHECK(!Warrior::InciteIsGuaranteed(word, 20000, false));
}
