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

#ifndef MANGOSSERVER_SPELLS_CLASSES_SHAMAN_ELEMENTAL_LAVAFLOWS_H
#define MANGOSSERVER_SPELLS_CLASSES_SHAMAN_ELEMENTAL_LAVAFLOWS_H

#include "spells/classes/shaman/Shaman.h"

/**
 * @file LavaFlows.h
 * @brief Lava Flows (51480, 51481, 51482): the haste a dispelled Flame Shock gives: the leaves of LavaFlows.cpp.
 *
 * The talent grants spell haste for 6 seconds when the shaman's Flame Shock is dispelled; the amount is the first
 * effect of the rank he holds (30, 60 or 90 percent). LavaFlows.cpp registers a remove row on Flame Shock (8050): when
 * a dispel takes the aura and its caster, alive, holds a rank, the caster casts the haste aura (65264) at himself with
 * the rank's amount in place of the aura's own 10.
 */

namespace Shaman
{
    /// Registers the remove row of Flame Shock (8050) on `registry`; answers 1, the rows registered.
    uint32 RegisterLavaFlows(SpellHandlerRegistry& registry);

    /// The haste percent for the ranks a shaman holds: `points3` for the third (`r3`), else `points2` for the second
    /// (`r2`), else `points1` for the first (`r1`), else 0. The points are the ranks' own first effects, read from the
    /// client's data by the caller.
    int32 LavaFlowsHaste(bool r1, bool r2, bool r3, int32 points1, int32 points2, int32 points3);
}

#endif
