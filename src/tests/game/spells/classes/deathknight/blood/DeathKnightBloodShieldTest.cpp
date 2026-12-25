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

/// Tests of deathknight/blood/BloodShield.cpp: it registers no row, and the shield's two numbers. Putting the shield
/// needs a unit on a map and is the harness scenarios' to prove.

#include "support/TestHarness.h"
#include "spells/classes/deathknight/blood/BloodShield.h"
#include "spells/handlers/SpellHandlerRegistry.h"

#include <cstddef>

TEST(DeathKnightBloodShield_TheFileRegistersNoRow)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(DeathKnight::RegisterBloodShield(registry), uint32(0));
    CHECK_EQ(registry.Count(), std::size_t(0));
}

TEST(DeathKnightBloodShield_TheFractionIsDroppedOnceAtTheEnd)
{
    CHECK_EQ(DeathKnight::BloodShieldPoints(62.34375f, 15913.45), 9921);
    CHECK_EQ(DeathKnight::BloodShieldPoints(62.34375f, 13837.81), 8627);
    CHECK_EQ(DeathKnight::BloodShieldPoints(62.34375f, 22051.6), 13747);
    CHECK_EQ(DeathKnight::BloodShieldPoints(0.0f, 15913.45), 0);
}

TEST(DeathKnightBloodShield_TheShieldsAddUpToHisMaximumHealth)
{
    CHECK_EQ(DeathKnight::BloodShieldKept(8180, 8627, 197683), 16807);
    CHECK_EQ(DeathKnight::BloodShieldKept(99000, 4364, 100000), 100000);
    CHECK_EQ(DeathKnight::BloodShieldKept(0, 4364, 100000), 4364);
    CHECK_EQ(DeathKnight::BloodShieldKept(2147483647, 2147483647, 4000000000u), 2147483647);
}
