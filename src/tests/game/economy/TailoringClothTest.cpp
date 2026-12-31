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
#include "economy/TailoringCloth.h"

// The extra cloth needs 400 Tailoring, a roll under 50 of 100 and a stack of cloth on the corpse.
TEST(TailoringCloth_Extra)
{
    CHECK(TailoringCloth::Extra(400, 0, 1));
    CHECK(TailoringCloth::Extra(525, 49, 2));
    CHECK(!TailoringCloth::Extra(525, 50, 1));
    CHECK(!TailoringCloth::Extra(525, 99, 1));
    CHECK(!TailoringCloth::Extra(399, 0, 1));
    CHECK(!TailoringCloth::Extra(0, 0, 1));
    CHECK(!TailoringCloth::Extra(525, 0, 0));

    uint32 won = 0;
    for (uint32 roll = 0; roll < 100; ++roll)
    {
        won += TailoringCloth::Extra(400, roll, 3) ? 1 : 0;
    }
    CHECK(won == TailoringCloth::CHANCE);
}
