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

#ifndef MANGOSSERVER_SPELLS_CLASSES_DRUID_BALANCE_STARFIRE_H
#define MANGOSSERVER_SPELLS_CLASSES_DRUID_BALANCE_STARFIRE_H

#include "spells/classes/druid/Druid.h"

/**
 * @file Starfire.h
 * @brief Starfire (2912) and the two damage over time spells it lengthens: the rows of Starfire.cpp.
 *
 * With Glyph of Starfire (54845), a Starfire that hits makes the druid's Moonfire (8921) or Sunfire (93402) on the
 * target longer by the glyph's step, up to the glyph's most for one application, and only when that application is
 * the newest of his two spells. The glyph's holder counts his applications in its first script word; each
 * application keeps its number in its second and the milliseconds already added in its first.
 */

namespace Druid
{
    /// The milliseconds one Starfire adds to a damage over time that has taken `alreadyMs`: a step of `stepSeconds`,
    /// held to `mostSeconds` in all.
    int32 StarfireMs(int32 alreadyMs, int32 stepSeconds, int32 mostSeconds);

    /// Registers the apply rows of Moonfire and Sunfire and Starfire's after-hit row on `registry`; answers 3.
    uint32 RegisterStarfire(SpellHandlerRegistry& registry);
}

#endif
