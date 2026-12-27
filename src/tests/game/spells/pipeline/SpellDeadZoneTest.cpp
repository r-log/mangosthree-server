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

/// The dead zone of spells/pipeline/SpellRules.h against the 4.3.4 client's range function: a row of SpellRange.dbc
/// with flag 2 (rows 74, 114, 155 and 197, which the hunter's shots, Shoot and Throw stand on) does not reach a target
/// in melee reach. Row 2, Combat Range, holds flag 1.

#include "support/TestHarness.h"

#include "data/dbc/DBCEnums.h"
#include "spells/pipeline/SpellRules.h"

TEST(SpellRules_PlayerDoesNotShootATargetInMeleeReach)
{
    CHECK_EQ(Spells::ShotTooClose(SPELL_RANGE_FLAG_RANGED, true, true, true), true);
    // out of melee reach the shot goes
    CHECK_EQ(Spells::ShotTooClose(SPELL_RANGE_FLAG_RANGED, true, true, false), false);
}

TEST(SpellRules_DeadZoneSparesCreaturesTheLandingCheckAndOtherRows)
{
    // a creature's shot is not refused
    CHECK_EQ(Spells::ShotTooClose(SPELL_RANGE_FLAG_RANGED, false, true, true), false);
    // a target that ran in during the cast is still hit
    CHECK_EQ(Spells::ShotTooClose(SPELL_RANGE_FLAG_RANGED, true, false, true), false);
    // the melee row and a row with no flag
    CHECK_EQ(Spells::ShotTooClose(SPELL_RANGE_FLAG_MELEE, true, true, true), false);
    CHECK_EQ(Spells::ShotTooClose(0, true, true, true), false);
}
