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

/// Tests of the spell power rule of Mental Quickness (Combat::SpellPowerFromAttackPower): an aura 366 holder's spell power
/// is the aura's percent of his attack power, not his attack power with the percent added to it. Scenario 1703 runs it on
/// a staged shaman.

#include "support/TestHarness.h"
#include "combat/SpellPowerFromAp.h"

TEST(ShamanMentalQuickness_TheSpellPowerIsThePercentOfTheAttackPower)
{
    // 55 percent of 1000 is 550, and not 1550 (the attack power with the percent added).
    CHECK_EQ(Combat::SpellPowerFromAttackPower(1000.0f, 55), 550);
    CHECK(Combat::SpellPowerFromAttackPower(1000.0f, 55) != 1550);
    // 100 percent is the attack power itself.
    CHECK_EQ(Combat::SpellPowerFromAttackPower(1000.0f, 100), 1000);
}

TEST(ShamanMentalQuickness_NoAttackPowerGivesNoSpellPower)
{
    CHECK_EQ(Combat::SpellPowerFromAttackPower(0.0f, 55), 0);
    CHECK_EQ(Combat::SpellPowerFromAttackPower(1000.0f, 0), 0);
}

TEST(ShamanMentalQuickness_TheFractionIsCutTowardZero)
{
    // 55 percent of 101 is 55.55; of 3 it is 1.65; both are cut, not rounded.
    CHECK_EQ(Combat::SpellPowerFromAttackPower(101.0f, 55), 55);
    CHECK_EQ(Combat::SpellPowerFromAttackPower(3.0f, 55), 1);
    CHECK_EQ(Combat::SpellPowerFromAttackPower(1.0f, 55), 0);
}
