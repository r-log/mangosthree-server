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

/// Tests of Combat::DazeChance (combat/MeleeChances.h): the chance a creature's swing from behind dazes.

#include "support/TestHarness.h"

#include "combat/MeleeChances.h"

#include <cmath>

namespace
{
    bool Near(float a, float b)
    {
        return std::fabs(a - b) <= 1e-4f;
    }
}

TEST(DazeChance_APlayerOfLevelFiveOrBelowIsNeverDazed)
{
    for (uint32 level = 1; level <= 5; ++level)
    {
        CHECK(Combat::DazeChance(level, true, level * 5, level * 5, false) == 0.0f);
    }
    CHECK(Combat::DazeChance(6, true, 30, 30, false) > 0.0f);
}

TEST(DazeChance_AgainstAnEqualLevelAttacker)
{
    CHECK(Near(Combat::DazeChance(10, true, 50, 50, false), 7.0f));
    CHECK(Near(Combat::DazeChance(30, true, 150, 150, false), 20.0f));
    CHECK(Near(Combat::DazeChance(85, true, 425, 425, false), 20.0f));
}

TEST(DazeChance_IsCappedAtForty)
{
    CHECK(Combat::DazeChance(30, true, 100, 425, false) == 40.0f);
}

TEST(DazeChance_ACreatureVictimKeepsItsChance)
{
    CHECK(Near(Combat::DazeChance(5, false, 25, 25, false), 3.75f));
}

TEST(DazeChance_ASwingAbsorbedWholeDoesNotDaze)
{
    CHECK(Combat::DazeChance(85, true, 425, 425, true) == 0.0f);
    CHECK(Combat::DazeChance(85, false, 425, 425, true) == 0.0f);
}
