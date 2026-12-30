/*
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

/// Transmute: Living Elements gives its zone's element, and a random one elsewhere.

#include "support/TestHarness.h"
#include "economy/LivingElements.h"

TEST(LivingElements_ElementOfZone)
{
    CHECK_EQ(LivingElements::ElementOfZone(616), LivingElements::VOLATILE_FIRE);
    CHECK_EQ(LivingElements::ElementOfZone(5042), LivingElements::VOLATILE_EARTH);
    CHECK_EQ(LivingElements::ElementOfZone(5034), LivingElements::VOLATILE_AIR);
    for (uint32 zone : { 4815u, 5144u, 5145u, 5146u })
    {
        CHECK_EQ(LivingElements::ElementOfZone(zone), LivingElements::VOLATILE_WATER);
    }
    CHECK_EQ(LivingElements::ElementOfZone(215), 0u);       // Mulgore
    CHECK_EQ(LivingElements::ElementOfZone(4922), 0u);      // Twilight Highlands
}
