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

#ifndef MANGOSSERVER_SPELLS_CLASSES_DRUID_RESTORATION_WILDGROWTH_H
#define MANGOSSERVER_SPELLS_CLASSES_DRUID_RESTORATION_WILDGROWTH_H

#include "spells/classes/druid/Druid.h"

/**
 * @file WildGrowth.h
 * @brief Wild Growth: whom it heals, and how its ticks fall.
 */

namespace Druid
{
    /// The SelectTargets, AuraApply and PeriodicTick rows of Wild Growth (48438); answers 3.
    uint32 RegisterWildGrowth(SpellHandlerRegistry& registry);

    /// The ticks a Wild Growth of `duration` deals at `period`, rounded up: a refresh adds the rest of the running
    /// tick to the duration, and that part ends in a tick of its own. 0 when either is not above 0.
    uint32 WildGrowthTicks(int32 duration, int32 period);

    /// What tick `tick` (1 for the first) of `ticks` adds to the flat tick: `basePart` times 0.4 at the first, down by
    /// even steps of 0.8 / (ticks - 1) to -0.4 at the last, so the ticks sum to the flat ones. `slowerPercent` shortens
    /// each step by that percent and keeps the first tick. Cut toward 0; 0 for fewer than two ticks, a tick past the
    /// last counted as the last.
    int32 WildGrowthOffset(int32 basePart, uint32 ticks, uint32 tick, int32 slowerPercent);
}

#endif
