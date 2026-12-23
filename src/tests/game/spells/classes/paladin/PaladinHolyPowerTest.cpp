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

/// Tests of the Holy Power rules that need no script: the bar the engine holds (power 9, three at most, a step every
/// 10 s out of combat), and the one engine rule that names a spell, Inquisition's duration for each Holy Power spent.
/// The used-Holy-Power reads of the effect-value and after-cast contexts are SpellScriptHooksTest's, and the table's
/// own rows AuraRuleTablesTest's; a spend in play is scenarios 2001 and 2002's.

#include "support/TestHarness.h"
#include "spells/data/tables/AuraRuleTables.h"
#include "game/spells/classes/paladin/PaladinTestHelpers.h"
#include "entities/unit/Unit.h"

TEST(PaladinHolyPower_TheBarIsPowerNineHoldingThreeAndStepsEveryTenSeconds)
{
    // Holy Power is power 9; a paladin's bar holds three (Unit::GetCreateMaxPowers) and, out of combat, steps down by
    // one every REGEN_TIME_HOLY_POWER (Player::RegenerateAll). The harness's scenario 2002 reads each step in play.
    CHECK_EQ(uint32(POWER_HOLY_POWER), uint32(9));
    CHECK_EQ(uint32(POWER_HOLY_POWER_DEFAULT), PaladinTests::HOLY_POWER_MAXIMUM);
    CHECK_EQ(uint32(REGEN_TIME_HOLY_POWER), uint32(10000));
}

TEST(PaladinHolyPower_OnlyInquisitionLastsItsDurationForEachHolyPowerSpent)
{
    // The table names Inquisition and nothing else: Zealotry (which makes Crusader Strike give 3), Divine Purpose
    // (which makes the next spender free and spend 3), Word of Glory and Crusader Strike last their own durations.
    CHECK(Spells::LastsPerHolyPower(PaladinTests::INQUISITION));
    CHECK(!Spells::LastsPerHolyPower(PaladinTests::ZEALOTRY));
    CHECK(!Spells::LastsPerHolyPower(PaladinTests::DIVINE_PURPOSE));
    CHECK(!Spells::LastsPerHolyPower(PaladinTests::WORD_OF_GLORY));
    CHECK(!Spells::LastsPerHolyPower(PaladinTests::CRUSADER_STRIKE));
}
