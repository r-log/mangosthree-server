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

/// Tests of deathknight/frost/RunicReturn.cpp: the one on-proc row it registers on the passive 61257 (in the game's
/// table and the golden too) and the rule of which events answer.

#include "support/TestHarness.h"
#include "support/SpellHandlerGolden.h"
#include "spells/classes/deathknight/frost/RunicReturn.h"
#include "data/dbc/SharedDefines.h"
#include "spells/data/SpellMgr.h"
#include "spells/hooks/OnProcHook.h"
#include "spells/hooks/Register.h"

#include <cstddef>
#include <utility>

namespace
{
    uint32 Mechanic(Mechanics mechanic)
    {
        return uint32(1) << (mechanic - 1);
    }
}

TEST(DeathKnightRunicReturn_TheFileHoldsOneOnProcRowForThePassiveInTheGame)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(DeathKnight::RegisterRunicReturn(registry), uint32(1));
    CHECK_EQ(registry.Count(), std::size_t(1));
    CHECK_EQ(registry.CountAt(OnProcHook::Key), std::size_t(1));
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(registry.Find<OnProcHook>(61257) != NULL);
    CHECK(game.Find<OnProcHook>(61257) == registry.Find<OnProcHook>(61257));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(OnProcHook::Key), uint32(61257))));
}

TEST(DeathKnightRunicReturn_ARootOrSnareOfAnotherUnitThatLandsAnswers)
{
    CHECK(DeathKnight::RunicReturnAnswers(true, PROC_EX_NORMAL_HIT, false, Mechanic(MECHANIC_ROOT)));
    CHECK(DeathKnight::RunicReturnAnswers(true, PROC_EX_CRITICAL_HIT, false, Mechanic(MECHANIC_SNARE)));
    CHECK(!DeathKnight::RunicReturnAnswers(true, PROC_EX_NORMAL_HIT, false, Mechanic(MECHANIC_STUN)));
    CHECK(!DeathKnight::RunicReturnAnswers(true, PROC_EX_NORMAL_HIT, true, Mechanic(MECHANIC_SNARE)));
    CHECK(!DeathKnight::RunicReturnAnswers(true, PROC_EX_MISS, false, Mechanic(MECHANIC_SNARE)));
    CHECK(!DeathKnight::RunicReturnAnswers(false, PROC_EX_NORMAL_HIT, false, Mechanic(MECHANIC_SNARE)));
}
