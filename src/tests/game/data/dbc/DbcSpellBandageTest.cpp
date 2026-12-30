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

/// The bandages whose client data names no bandage mechanic.

#include "support/TestHarness.h"
#include "data/dbc/DBCStructure.h"

TEST(DbcSpellBandage_EveryBandageBeforeTheCataclysmIsListed)
{
    // Linen (746) to Heavy Frostweave (45544), the battleground ones and Dense Frostweave (51803)
    uint32 const bandages[] = { 746, 1159, 3267, 3268, 7926, 7927, 10838, 10839, 18608, 18610, 23567, 23568, 23569,
                                23696, 24412, 24413, 24414, 27030, 27031, 45543, 45544, 51803 };
    for (uint32 bandage : bandages)
    {
        CHECK(IsBandageWithoutMechanic(bandage));
    }

    // the client's data names the mechanic of the Embersilk ones; Recently Bandaged and Anti-Venom are no bandage
    CHECK(!IsBandageWithoutMechanic(74553));
    CHECK(!IsBandageWithoutMechanic(11196));
    CHECK(!IsBandageWithoutMechanic(7932));
    CHECK(!IsBandageWithoutMechanic(747));
}
