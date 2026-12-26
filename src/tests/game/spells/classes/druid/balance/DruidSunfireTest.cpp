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
#include "spells/classes/druid/balance/Sunfire.h"
#include "spells/data/tables/StackingTables.h"
#include "spells/handlers/SpellHandlerRegistry.h"

/**
 * @file DruidSunfireTest.cpp
 * @brief Sunfire (spells/classes/druid/balance/Sunfire.cpp): it has no row, and it shares Moonfire's slot.
 */

TEST(DruidSunfire_TheButtonHasNoRowOfItsOwn)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Druid::RegisterSunfire(registry), uint32(0));
    CHECK_EQ(registry.Count(), std::size_t(0));
}

TEST(DruidSunfire_MoonfireAndSunfireShareADruidsSlot)
{
    CHECK(Spells::SharesCastersSlot(8921, 93402));
    CHECK(Spells::SharesCastersSlot(93402, 8921));
    CHECK(!Spells::SharesCastersSlot(8921, 8921));
    CHECK(!Spells::SharesCastersSlot(93402, 93402));
    CHECK(!Spells::SharesCastersSlot(8921, 2912));
    CHECK(!Spells::SharesCastersSlot(2912, 93402));
}
