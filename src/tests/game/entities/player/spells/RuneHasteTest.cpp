/**
 * MaNGOS is a full featured server for World of Warcraft, supporting
 * the following clients: 1.12.x, 2.4.3, 3.3.5a, 4.3.4a and 5.4.8
 *
 * Copyright (C) 2005-2026 MaNGOS <https://getmangos.eu>
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program. If not, see <https://www.gnu.org/licenses/>.
 *
 * World of Warcraft, and all World of Warcraft or Warcraft art, images,
 * and lore are copyrighted by Blizzard Entertainment, Inc.
 */

/// The haste of one spell from two casters on the runes (RuneMgr::HasteFactorOnce).

#include "support/TestHarness.h"

#include "entities/player/spells/RuneMgr.h"

#include <set>

TEST(RuneHaste_TwoCastersCopiesOfOneHasteBuffCountOnce)
{
    std::set<uint32> counted;
    float const first = RuneMgr::HasteFactorOnce(counted, 49016, true, 20);
    float const second = RuneMgr::HasteFactorOnce(counted, 49016, true, 20);
    float const other = RuneMgr::HasteFactorOnce(counted, 2825, true, 30);
    CHECK_EQ(first, RuneMgr::HasteFactor(20));
    CHECK_EQ(second, 1.0f);
    CHECK_EQ(other, RuneMgr::HasteFactor(30));
    CHECK_EQ(RuneMgr::HasteFactorOnce(counted, 49016, false, 20), RuneMgr::HasteFactor(20));
}
