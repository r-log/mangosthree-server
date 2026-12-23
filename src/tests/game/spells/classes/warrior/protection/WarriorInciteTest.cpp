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

/// Tests of warrior/protection/Incite.cpp: the four on-proc rows (one on each rank and one on 86627, in the game's
/// table and the golden too), the stamp the row on 86627 keeps (the game time of Heroic Strike's cast end, never 0) and
/// the guaranteed-critical rule: a critical at the stamped game time is the guaranteed one (the proc fails); a critical
/// at another time and a cleared stamp are not. Scenario 1905 records the guaranteed critical on the engine's path.

#include "support/TestHarness.h"
#include "support/SpellHandlerGolden.h"
#include "game/spells/classes/warrior/WarriorTestHelpers.h"
#include "spells/classes/warrior/protection/Incite.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/hooks/OnProcHook.h"

#include <cstddef>
#include <utility>

TEST(WarriorIncite_TheFileHoldsAnOnProcRowOnEachRankAndOnTheBuff)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Warrior::RegisterIncite(registry), uint32(4));
    CHECK_EQ(registry.Count(), std::size_t(4));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(OnProcHook::Key), std::size_t(4));
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    for (uint32 id : { Warrior::INCITE_RANK_1, Warrior::INCITE_RANK_2, Warrior::INCITE_RANK_3, Warrior::INCITE_BUFF })
    {
        CHECK(registry.Find<OnProcHook>(id) != NULL);
        CHECK(game.Find<OnProcHook>(id) == registry.Find<OnProcHook>(id));
        CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(OnProcHook::Key), id)));
    }
}

TEST(WarriorIncite_TheStampIsTheGameTimeAndNeverZero)
{
    CHECK_EQ(Warrior::InciteStamp(1000), int32(1000));
    CHECK_EQ(Warrior::InciteStamp(4294967295u), int32(-1));
    // the one moment that would read as no stamp is moved by a millisecond
    CHECK_EQ(Warrior::InciteStamp(0), int32(1));
}

TEST(WarriorIncite_ACriticalAtTheStampedTimeIsTheGuaranteedOne)
{
    int32 const stamp = Warrior::InciteStamp(5000);

    // the cast end and the hit run at one game time: the guaranteed critical
    CHECK(Warrior::InciteIsGuaranteed(stamp, 5000));

    // a critical at any other time, earlier or later: a natural one
    CHECK(!Warrior::InciteIsGuaranteed(stamp, 5001));
    CHECK(!Warrior::InciteIsGuaranteed(stamp, 4999));
    CHECK(!Warrior::InciteIsGuaranteed(stamp, 15000));

    // no stamp, or a cleared one: a natural critical
    CHECK(!Warrior::InciteIsGuaranteed(0, 5000));
    CHECK(!Warrior::InciteIsGuaranteed(0, 0));

    // a stamp and a critical at game time 0 meet at 1
    CHECK(Warrior::InciteIsGuaranteed(Warrior::InciteStamp(0), 0));
}
