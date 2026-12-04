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

#ifndef MANGOSSERVER_SPELLS_CLASSES_SHAMAN_ENHANCEMENT_FROZENPOWER_H
#define MANGOSSERVER_SPELLS_CLASSES_SHAMAN_ENHANCEMENT_FROZENPOWER_H

#include "spells/classes/shaman/Shaman.h"

/**
 * @file FrozenPower.h
 * @brief Frozen Power (63373, 63374): the root of a Frost Shock used from afar: the leaves of FrozenPower.cpp.
 *
 * The talent's text reads "your Frost Shock has a 50 / 100 percent chance to root the target in ice for 5 sec when used
 * on targets at or further than 15 yards from you". Freeze (63685) is the root (effect 0, 15 yards in its base points,
 * 5 seconds); effect 1 of each rank holds the chance. FrozenPower.cpp registers an after-hit row on Frost Shock (8056):
 * after the shock's damage landed, so the damage does not break the root, it casts Freeze at the target.
 */

namespace Shaman
{
    /// Registers Frost Shock's after-hit row on `registry`; answers 1, the rows registered.
    uint32 RegisterFrozenPower(SpellHandlerRegistry& registry);

    /// Whether a Frost Shock roots its target: the target is `distance` yards away, at or beyond `minYards`, and the
    /// shaman holds rank 2 (`rankTwo`: always), or rank 1 (`rankOne`) and `roll` (0 to 99, as irand(0, 99) rolls) is
    /// below the rank's chance `rankOnePercent`; never with neither rank.
    bool FrozenPowerRoots(float distance, int32 minYards, bool rankOne, bool rankTwo, int32 roll, int32 rankOnePercent);
}

#endif
