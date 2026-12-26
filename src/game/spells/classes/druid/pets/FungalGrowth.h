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

#ifndef MANGOSSERVER_SPELLS_CLASSES_DRUID_PETS_FUNGALGROWTH_H
#define MANGOSSERVER_SPELLS_CLASSES_DRUID_PETS_FUNGALGROWTH_H

#include "spells/classes/druid/Druid.h"

class Unit;

/**
 * @file FungalGrowth.h
 * @brief Fungal Growth (78788, 78789): the ground a detonated Wild Mushroom and a dying treant leave, which slows the
 * enemies around it.
 */

namespace Druid
{
    /// The summon of the growth the talent `druid` holds leaves: 81291 (rank 1), 81283 (rank 2), or 0 without it.
    uint32 FungalGrowthOf(Unit const& druid);

    /// The aura a growth's creature wears: 81289 for 43497 (rank 1), 81282 for 43484 (rank 2), 0 for any other.
    uint32 GrowthAura(uint32 creatureEntry);

    /// The yards a growth slows within: "covering the area within 8 yards" (the text of 78788; the radii of the two
    /// slows are 10 and 5).
    float const GROWTH_YARDS = 8.0f;

    /// The rows of the growth's two slows and of the treant's death, and the growth's creature AI; answers 3.
    uint32 RegisterFungalGrowth(SpellHandlerRegistry& registry);
}

#endif
