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

#ifndef MANGOSSERVER_SPELLS_CLASSES_SHAMAN_ELEMENTAL_EARTHQUAKE_H
#define MANGOSSERVER_SPELLS_CLASSES_SHAMAN_ELEMENTAL_EARTHQUAKE_H

#include "spells/classes/shaman/Shaman.h"

/**
 * @file Earthquake.h
 * @brief Earthquake (61882), the Elemental talent spell: the leaves of Earthquake.cpp.
 *
 * The cast (2.5 s, 8 yards, 10 s) makes a ground area (effect 0, a persistent area aura) and a dummy aura on the shaman
 * (effect 1) that ticks every second. Each tick casts Earthquake's shake (77478) at the point of the shaman's area; the
 * shake hits the enemies within 8 yards of it (effect 0, physical damage scaled by 0.324 of the level's scaling class
 * and 0.11 of the shaman's spell power) and its effect 1, a script effect of value 10, is the chance in percent that each
 * enemy hit is knocked down: Earthquake.cpp casts Earthquake's stun (77505, 2 s) at it when the roll is below that value.
 */

namespace Shaman
{
    /// Registers Earthquake's two rows on `registry`: the periodic-tick row of 61882 (effect 1) and the dummy-effect row
    /// of 77478 (effect 1); answers 2, the rows registered.
    uint32 RegisterEarthquake(SpellHandlerRegistry& registry);

    /// Whether the knock-down roll `roll` (0 to 99) is a knock-down at `chance` percent: below it, as roll_chance_i rolls.
    /// Never for a chance of 0 or less, always for 100 or more.
    bool EarthquakeKnocks(int32 chance, int32 roll);
}

#endif
