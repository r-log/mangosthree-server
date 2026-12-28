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

/// A percent factor taken off a stat's product (UnitDefines.h): the product reads what it read before the factor.

#include "support/TestHarness.h"

#include "entities/unit/UnitDefines.h"

TEST(UnitStatFactor_AFactorTakenOffLeavesTheProductItWasPutOn)
{
    // 1.0 with 1% on and off again: the float quotient alone can read 0.99999994, which cuts a stat of 100 to 99
    float const on = 1.0f * 1.01f;
    CHECK(WithoutStatFactor(on, 1.01f) == 1.0f);
    for (int percent = 1; percent <= 100; ++percent)
    {
        float const factor = (100.0f + float(percent)) / 100.0f;
        CHECK(WithoutStatFactor(1.0f * factor, factor) == 1.0f);
        CHECK(WithoutStatFactor(1.05f * factor, factor) == 1.05f);
    }
}
