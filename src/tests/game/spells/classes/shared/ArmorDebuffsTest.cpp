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

/// Tests of the armor debuffs' hand-over (spells/classes/shared/ArmorDebuffs.cpp): the rows the file registers, in the
/// game's table and the golden too, and the stacks the new holder takes. Scenario 3036 records the rule in play.

#include "support/TestHarness.h"
#include "support/SpellHandlerGolden.h"
#include "spells/classes/shared/ArmorDebuffs.h"
#include "spells/hooks/AuraApplyHook.h"
#include "spells/handlers/SpellHandlerRegistry.h"

#include <cstddef>
#include <utility>

TEST(ArmorDebuffs_RegistersItsRows)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Shared::RegisterArmorDebuffs(registry), uint32(4));
    CHECK_EQ(registry.Count(), std::size_t(4));
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    for (uint32 spell : { 58567u, 91565u, 95466u, 95467u })
    {
        CHECK(game.Find<AuraApplyHook>(spell) != NULL);
        CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AuraApplyHook::Key), spell)));
    }
}

TEST(ArmorDebuffs_TheMovedStacksTakeOneMoreUpToTheLimit)
{
    CHECK_EQ(Shared::MovedStacks(1, 3), uint32(2));
    CHECK_EQ(Shared::MovedStacks(3, 3), uint32(3));
    CHECK_EQ(Shared::MovedStacks(0, 3), uint32(0));
}
