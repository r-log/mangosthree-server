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

/// Tests of Spells::SummonSpotBearing (spells/pipeline/SummonRules.h): the spots of the summon targets 41 to 44 around
/// the caster, and Summon Embers' third helper, front center. Scenario 4103 reads the three embers' positions.

#include "support/TestHarness.h"

#include "data/dbc/SharedDefines.h"
#include "spells/pipeline/SummonRules.h"
#include "Utilities/MathDefines.h"

#include <cmath>

namespace
{
    /// The bearing of the spot in degrees, -1 for none.
    int32 DegreesOf(uint32 spellId, uint32 effIndex, uint32 target)
    {
        float bearing = 0.0f;
        return Spells::SummonSpotBearing(spellId, effIndex, target, bearing)
                   ? int32(std::lround(bearing * 180.0f / M_PI_F)) : -1;
    }
}

TEST(SummonSpot_TheFourTotemTargetsStandAtTheFourCorners)
{
    CHECK_EQ(DegreesOf(15093, 0, TARGET_TOTEM_FIRE), int32(45));
    CHECK_EQ(DegreesOf(15093, 0, TARGET_TOTEM_AIR), int32(135));
    CHECK_EQ(DegreesOf(15093, 0, TARGET_TOTEM_WATER), int32(225));
    CHECK_EQ(DegreesOf(15093, 0, TARGET_TOTEM_EARTH), int32(315));
    CHECK(Spells::kTotemPlacementDistance == 3.0f);
}

TEST(SummonSpot_OnlySummonEmbersThirdHelperStandsFrontCenter)
{
    CHECK_EQ(DegreesOf(10869, 2, TARGET_EFFECT_SELECT), int32(0));
    // another effect of it, and another spell's effect on the caster's spot, have no spot of their own
    CHECK_EQ(DegreesOf(10869, 0, TARGET_EFFECT_SELECT), int32(-1));
    CHECK_EQ(DegreesOf(15093, 2, TARGET_EFFECT_SELECT), int32(-1));
    CHECK_EQ(DegreesOf(10869, 2, TARGET_SELF), int32(-1));
}
