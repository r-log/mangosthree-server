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

#include "support/TestHarness.h"
#include "spells/classes/hunter/marksmanship/CarefulAim.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/hooks/CritChanceHook.h"
#include "support/SpellHandlerGolden.h"

#include <utility>

/**
 * @file HunterCarefulAimTest.cpp
 * @brief Careful Aim (spells/classes/hunter/marksmanship/CarefulAim.cpp): the four shots' rows and the health
 * threshold.
 */

TEST(HunterCarefulAim_TheFourShotsHaveTheirRows)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Hunter::RegisterCarefulAim(registry), uint32(4));
    CHECK_EQ(registry.Count(), std::size_t(4));

    for (uint32 spell : { 19434u, 56641u, 77767u, 82928u })
    {
        CHECK(SpellHandlerRegistry::Game().Find<CritChanceHook>(spell) != NULL);
        CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(CritChanceHook::Key), spell)));
    }
}

TEST(HunterCarefulAim_TheTargetIsAboveThePercent)
{
    CHECK(!Hunter::IsAboveHealth(900, 1000, 90));       // at the percent
    CHECK(Hunter::IsAboveHealth(901, 1000, 90));
    CHECK(Hunter::IsAboveHealth(1000, 1000, 90));
    CHECK(!Hunter::IsAboveHealth(0, 0, 90));
}
