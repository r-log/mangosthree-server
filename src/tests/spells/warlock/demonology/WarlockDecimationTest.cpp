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

/// Tests of the leaves of the warlock's decimation (demonology/Decimation.cpp).

#include "support/TestHarness.h"
#include "spells/classes/warlock/demonology/Decimation.h"

TEST(WarlockHavocWards_DecimationActsAtOrBelowTheTalentsPercentOfTheVictimsHealth)
{
    // 2500 of 10000 is at 25, 2501 is not, 2550 (25.5 percent, which the engine's whole-percent cut took) is not, 2600
    // (26 percent) is not; a boss's health past 42.9 million (where the cut's 32-bit product overflowed) reads exactly.
    CHECK(Warlock::DecimationTakes(2500, 10000, 25));
    CHECK(Warlock::DecimationTakes(2499, 10000, 25));
    CHECK(!Warlock::DecimationTakes(2501, 10000, 25));
    CHECK(!Warlock::DecimationTakes(2550, 10000, 25));
    CHECK(Warlock::DecimationTakes(50000000, 200000000, 25));
    CHECK(!Warlock::DecimationTakes(50000001, 200000000, 25));
    CHECK(!Warlock::DecimationTakes(2600, 10000, 25));
    CHECK(Warlock::DecimationTakes(2000, 10000, 25));
    CHECK(!Warlock::DecimationTakes(10000, 10000, 25));

    // A victim at no health is below any percent of 0 or more; no maximum and a percent below 0 take nothing.
    CHECK(Warlock::DecimationTakes(0, 10000, 25));
    CHECK(Warlock::DecimationTakes(0, 10000, 0));
    CHECK(!Warlock::DecimationTakes(1, 10000, 0));
    CHECK(!Warlock::DecimationTakes(0, 0, 25));
    CHECK(!Warlock::DecimationTakes(2500, 10000, -1));

    // A boss's health is reckoned wide.
    CHECK(Warlock::DecimationTakes(1000000000u, 4000000000u, 25));
    CHECK(!Warlock::DecimationTakes(1000000001u, 4000000000u, 25));
}
