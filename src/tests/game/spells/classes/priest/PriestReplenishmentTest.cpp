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

/// Tests of the Replenishment amount Vampiric Touch's aura gives (the pure function the engine's periodic energize
/// body calls, spells/handlers/AuraPeriodicHandlers.cpp): a percent of the maximum mana for each ten seconds of its
/// period, rounded to the nearest whole mana.

#include "support/TestHarness.h"
#include "data/dbc/DBCStructure.h"

/// The mana one tick of Replenishment gives, defined by the engine's periodic energize body
/// (spells/handlers/AuraPeriodicHandlers.cpp).
uint32 ReplenishmentTickAmount(uint32 maxMana, int32 basePoints, uint32 periodMs);

TEST(PriestVampiric_ReplenishmentGivesItsPercentOfTheMaximumManaForEachTenSecondsOfItsPeriod)
{
    // Replenishment's effect holds 1 and 1000 ms: a tick is 0.1% of the maximum mana, rounded to the nearest whole
    // mana. The retail ticks: 27 on 26933 maximum mana, 140 on 139935.
    CHECK_EQ(ReplenishmentTickAmount(26933, 1, 1000), uint32(27));
    CHECK_EQ(ReplenishmentTickAmount(139935, 1, 1000), uint32(140));
    CHECK_EQ(ReplenishmentTickAmount(100000, 1, 1000), uint32(100));
    CHECK_EQ(ReplenishmentTickAmount(1000, 1, 1000), uint32(1));
    CHECK_EQ(ReplenishmentTickAmount(499, 1, 1000), uint32(0));
    CHECK_EQ(ReplenishmentTickAmount(500, 1, 1000), uint32(1));

    // The percent is the effect's base value and the time its period: 10 s of it is the whole percent.
    CHECK_EQ(ReplenishmentTickAmount(100000, 1, 10000), uint32(1000));
    CHECK_EQ(ReplenishmentTickAmount(100000, 2, 1000), uint32(200));
    CHECK_EQ(ReplenishmentTickAmount(100000, 1, 500), uint32(50));

    // No mana, no percent, no period or a percent below 0 give none; a maximum that would overflow 32 bits scaled
    // is no wrap.
    CHECK_EQ(ReplenishmentTickAmount(0, 1, 1000), uint32(0));
    CHECK_EQ(ReplenishmentTickAmount(100000, 0, 1000), uint32(0));
    CHECK_EQ(ReplenishmentTickAmount(100000, -1, 1000), uint32(0));
    CHECK_EQ(ReplenishmentTickAmount(100000, 1, 0), uint32(0));
    CHECK_EQ(ReplenishmentTickAmount(4000000000u, 1, 1000), uint32(4000000));
}
