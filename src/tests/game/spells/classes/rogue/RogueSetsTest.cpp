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
#include "combat/SpellBonus.h"
#include "spells/classes/rogue/RogueSets.h"
#include "spells/classes/rogue/combat/Sprint.h"
#include "spells/data/tables/StackingTables.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/hooks/AuraApplyHook.h"
#include "spells/hooks/AuraRemoveHook.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/OnProcHook.h"
#include "support/SpellHandlerGolden.h"

#include <utility>

/**
 * @file RogueSetsTest.cpp
 * @brief The rogue's set bonuses (spells/classes/rogue/RogueSets.cpp) and Sprint (combat/Sprint.cpp): the tick of
 * Burning Wounds, their rows and the pair Burning Wounds stands in.
 */

TEST(RogueSets_BurningWoundsTickIsATenthOfTheHitOverTwoTicks)
{
    CHECK_EQ(Combat::HitShareTick(2000, 1.0f, 10, 2), 100);
    CHECK_EQ(Combat::HitShareTick(2160, 1.08f, 10, 2), 100);
    CHECK_EQ(Combat::HitShareTick(19, 1.0f, 10, 2), 0);
}

TEST(RogueSets_BurningWoundsStandsBesideItsIconMates)
{
    CHECK(Spells::StandsBesideIconMates(99173));
}

TEST(RogueSets_HasItsRows)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Rogue::RegisterRogueSets(registry), uint32(5));
    CHECK_EQ(Rogue::RegisterSprint(registry), uint32(2));
    CHECK_EQ(registry.Count(), std::size_t(7));

    std::pair<uint32, uint32> const keys[] =
    {
        { CheckProcHook::Key, 23582 }, { CheckProcHook::Key, 99174 }, { OnProcHook::Key, 23582 },
        { OnProcHook::Key, 99174 }, { AuraApplyHook::Key, 2983 }, { AuraRemoveHook::Key, 2983 },
        { OnProcHook::Key, 37168 },
    };
    for (std::pair<uint32, uint32> const& key : keys)
    {
        CHECK(SpellHandlerGolden::Holds(key));
    }
}
