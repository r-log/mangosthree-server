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

/// Tests of survival/LockAndLoad.cpp: what counts as a trap that caught somebody and the four proc rows.

#include "support/TestHarness.h"
#include "support/SpellHandlerGolden.h"
#include "spells/classes/hunter/survival/LockAndLoad.h"
#include "spells/data/SpellMgr.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/hooks/OnProcHook.h"

#include <cstddef>
#include <utility>

TEST(HunterLockAndLoad_AFreezingTrapCatchesAtItsHitAloneAndAnIceTrapAtAnyEvent)
{
    CHECK(Hunter::TrapCaught(true, PROC_EX_NORMAL_HIT));
    CHECK(Hunter::TrapCaught(true, PROC_EX_CRITICAL_HIT));
    CHECK(!Hunter::TrapCaught(true, PROC_EX_CAST_END));
    CHECK(!Hunter::TrapCaught(true, PROC_EX_IMMUNE));
    CHECK(Hunter::TrapCaught(false, PROC_EX_NORMAL_HIT));
    CHECK(Hunter::TrapCaught(false, PROC_EX_CRITICAL_HIT));
    CHECK(Hunter::TrapCaught(false, PROC_EX_CAST_END));
}

TEST(HunterLockAndLoad_TheFileHoldsItsRowsInTheGame)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Hunter::RegisterLockAndLoad(registry), uint32(4));
    CHECK_EQ(registry.Count(), std::size_t(4));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(OnProcHook::Key), std::size_t(4));
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    for (uint32 rank : { 56333u, 56336u, 56342u, 56343u })
    {
        CHECK(registry.Find<OnProcHook>(rank) != NULL);
        CHECK(game.Find<OnProcHook>(rank) == registry.Find<OnProcHook>(rank));
        CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(OnProcHook::Key), rank)));
    }
}
