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

#include "entities/player/social/Championing.h"

using namespace Championing;

TEST(Championing_every_capital_city_tabard_names_its_city)
{
    uint32 const cities[] = { 72, 47, 69, 54, 930, 1134, 76, 530, 68, 81, 911, 1133 };
    uint32 i = 0;
    for (Capital const& capital : CAPITALS)
    {
        CHECK_EQ(capital.faction, cities[i++]);
    }
    CHECK_EQ(i, 12u);
}

TEST(Championing_northrend_tabard_counts_in_heroics_and_level_75_normals)
{
    CHECK(FactionTabardCounts(75, true, 75, false, 80));
    CHECK(FactionTabardCounts(75, true, 70, true, 80));
    CHECK(!FactionTabardCounts(75, true, 70, false, 72));
    CHECK(!FactionTabardCounts(75, false, 85, true, 85));
}

TEST(Championing_cataclysm_tabard_counts_where_the_victim_is_level_84_or_more)
{
    CHECK(FactionTabardCounts(85, false, 83, false, 84));     // Grim Batol on normal
    CHECK(FactionTabardCounts(85, false, 15, true, 85));      // the Deadmines on heroic
    CHECK(!FactionTabardCounts(85, false, 77, false, 81));    // Blackrock Caverns on normal
    CHECK(!FactionTabardCounts(85, true, 75, true, 82));      // a Northrend heroic
    CHECK(!FactionTabardCounts(1, false, 83, true, 85));
}
