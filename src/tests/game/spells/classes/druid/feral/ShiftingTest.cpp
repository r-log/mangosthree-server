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
#include "spells/classes/druid/feral/Shifting.h"

/**
 * @file ShiftingTest.cpp
 * @brief What a shift of form frees a druid of (spells/classes/druid/feral/Shifting.cpp): which shifts end roots and
 * which slows stay.
 */

namespace
{
    ShapeshiftForm const SHIFTS[] = { FORM_NONE, FORM_CAT, FORM_BEAR, FORM_TRAVEL, FORM_AQUA, FORM_MOONKIN,
                                      FORM_TREE, FORM_FLIGHT, FORM_FLIGHT_EPIC };
}

TEST(DruidShifting_OnlyMoonkinFormEndsRootsWithoutDisentanglement)
{
    for (ShapeshiftForm form : SHIFTS)
    {
        CHECK_EQ(Druid::ShiftEndsRoots(form, false), form == FORM_MOONKIN);
    }
}

TEST(DruidShifting_ASlowThatSlowsAttacksOrCastsTooEnds)
{
    // Chilled (7321), Slow (31589) and Infected Wounds (58180) carry "slowed" on their second effect
    CHECK_EQ(MECHANIC_NOT_REMOVED_BY_SHAPESHIFT & (1 << (MECHANIC_SLOWED - 1)), 0);
    CHECK_EQ(MECHANIC_NOT_REMOVED_BY_SHAPESHIFT & (1 << (MECHANIC_SNARE - 1)), 0);
    CHECK(MECHANIC_NOT_REMOVED_BY_SHAPESHIFT & (1 << (MECHANIC_DAZE - 1)));
    CHECK(MECHANIC_NOT_REMOVED_BY_SHAPESHIFT & (1 << (MECHANIC_STUN - 1)));
}

TEST(DruidShifting_EveryShiftEndsRootsWithDisentanglement)
{
    for (ShapeshiftForm form : SHIFTS)
    {
        CHECK(Druid::ShiftEndsRoots(form, true));
    }
}
