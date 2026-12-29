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

/// Which of an effect's two radii SpellEffectEntry::GetRadiusIndex gives.

#include "support/TestHarness.h"
#include "data/dbc/DBCStructure.h"

namespace
{
    uint32 RadiusOf(uint32 spellId, uint32 effect, uint32 first, uint32 second)
    {
        SpellEffectEntry entry = SpellEffectEntry();
        entry.SpellID = spellId;
        entry.EffectIndex = effect;
        entry.EffectRadiusIndex_0 = first;
        entry.EffectRadiusIndex_1 = second;
        return entry.GetRadiusIndex();
    }
}

TEST(DbcSpellRadius_AnEffectWhoseTextPrintsTheSecondRadiusUsesIt)
{
    // Meteor Strike (74648) prints $A1, Laser Strike (81067) $A2: the second radius, on that effect alone
    CHECK_EQ(RadiusOf(74648, 0, 40, 9), uint32(9));
    CHECK_EQ(RadiusOf(81067, 1, 40, 9), uint32(9));
    CHECK_EQ(RadiusOf(81067, 0, 40, 9), uint32(40));

    // Dark Fissure's placing dummy keeps the first
    CHECK_EQ(RadiusOf(76047, 0, 40, 9), uint32(40));

    // a spell printing another's text takes the second as that one does
    CHECK_EQ(RadiusOf(91468, 0, 40, 9), uint32(9));
    CHECK_EQ(RadiusOf(101228, 0, 40, 9), uint32(9));

    // every other effect keeps the first, and an effect with one radius its one
    CHECK_EQ(RadiusOf(1449, 0, 40, 9), uint32(40));
    CHECK_EQ(RadiusOf(74648, 0, 40, 0), uint32(40));
    CHECK_EQ(RadiusOf(1449, 0, 0, 9), uint32(9));
    CHECK_EQ(RadiusOf(74648, 0, 0, 0), uint32(0));
}
