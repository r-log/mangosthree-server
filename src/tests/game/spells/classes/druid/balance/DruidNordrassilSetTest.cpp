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
#include "spells/classes/druid/balance/NordrassilSet.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/hooks/DamageDoneHook.h"
#include "support/SpellHandlerGolden.h"

#include <utility>

/**
 * @file DruidNordrassilSetTest.cpp
 * @brief The Nordrassil bonuses (spells/classes/druid/balance/NordrassilSet.cpp): the done row of Starfire.
 */

TEST(DruidNordrassilSet_StarfireHoldsItsDoneRow)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Druid::RegisterNordrassilSet(registry), uint32(1));
    CHECK_EQ(registry.Count(), std::size_t(1));
    CHECK(registry.Find<DamageDoneHook>(2912) != NULL);
    CHECK(SpellHandlerRegistry::Game().Find<DamageDoneHook>(2912) == registry.Find<DamageDoneHook>(2912));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(DamageDoneHook::Key), uint32(2912))));
}
