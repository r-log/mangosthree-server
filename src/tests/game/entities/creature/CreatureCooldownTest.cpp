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

/// A creature's cooldown ends are kept in milliseconds since the epoch: a pet's to the millisecond, another creature's
/// on whole seconds; the pet cooldown table keeps seconds, rounded up.
#include "support/TestHarness.h"
#include "entities/creature/Creature.h"

TEST(CreatureCooldown_APetsEndKeepsItsMilliseconds)
{
    CHECK_EQ(Creature::CooldownEnd(1000500, 6411, false), time_t(1006911));
    CHECK_EQ(Creature::CooldownEnd(1000500, 0, false), time_t(1000500));
}

TEST(CreatureCooldown_AnotherCreaturesEndFallsOnAWholeSecond)
{
    CHECK_EQ(Creature::CooldownEnd(1000500, 6411, true), time_t(1006000));
    CHECK_EQ(Creature::CooldownEnd(1000999, 0, true), time_t(1000000));
}

TEST(CreatureCooldown_ASavedEndIsRoundedUpToSeconds)
{
    CHECK_EQ(Creature::CooldownSaveSeconds(1006000), uint64(1006));
    CHECK_EQ(Creature::CooldownSaveSeconds(1006001), uint64(1007));
    CHECK_EQ(Creature::CooldownSaveSeconds(1006999), uint64(1007));
    CHECK_EQ(Creature::CooldownSaveSeconds(0), uint64(0));
}
