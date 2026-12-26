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

#ifndef MANGOSSERVER_SPELLS_CLASSES_DRUID_RESTORATION_EFFLORESCENCE_H
#define MANGOSSERVER_SPELLS_CLASSES_DRUID_RESTORATION_EFFLORESCENCE_H

#include "spells/classes/druid/Druid.h"

#include <list>

class Unit;

/**
 * @file Efflorescence.h
 * @brief Efflorescence (34151, 81274, 81275): the rows and leaves of Efflorescence.cpp.
 *
 * The talent works from Swiftmend alone (Swiftmend.cpp casts the circle 81262 at its target's feet), so the talent's
 * own proc is refused. Each tick of the circle casts the heal 81269 at its point for the pulse the circle holds, on the
 * three most hurt units in it.
 */

namespace Druid
{
    /// Registers Efflorescence's rows on `registry`; answers 5, the rows registered.
    uint32 RegisterEfflorescence(SpellHandlerRegistry& registry);

    /// The heal of one pulse: `percent` of the whole Swiftmend `swiftmend`, cut to a whole number.
    int32 EfflorescencePulse(uint32 swiftmend, int32 percent);

    /// Keeps in `units` the `count` living ones of the lowest health percent, the lowest first.
    void KeepMostHurt(std::list<Unit*>& units, uint32 count);
}

#endif
