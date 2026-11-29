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

#ifndef MANGOSSERVER_SPELLS_CLASSES_WARLOCK_DEMONICCIRCLE_H
#define MANGOSSERVER_SPELLS_CLASSES_WARLOCK_DEMONICCIRCLE_H

#include "spells/classes/warlock/Warlock.h"

/**
 * @file DemonicCircle.h
 * @brief Demonic Circle: Summon (48018) and Demonic Circle: Teleport (48020): the leaves of DemonicCircle.cpp.
 *
 * The summon puts a circle (the object 191083, in the warlock's first object slot) at his feet and a 6 minute aura
 * on him whose first effect ticks every second; the teleport "teleports you to your Demonic Circle and removes all
 * snare effects" and needs an aura of the caster's, 62388, a spell of the server's own table that no client record
 * holds. The retail 4.3.4 sniff (build 15595, 2012-05-28), packets 32206 to 32431, 37500 to 37502 and 59294, shows
 * 62388 on the warlock 1,014 ms after the summon, refreshed about every second, and standing when the teleport is
 * cast. The client's text gives the circle's reach as the teleport's own range, 40 yards. DemonicCircle.cpp registers
 * three rows: the periodic-tick row of 48018's first effect, which keeps 62388 on the warlock while the circle is
 * within that range of him and takes it off when it is farther, or gone; the aura-remove row of 48018, which takes
 * 62388 off with the summon aura; and the after-cast row of 48020, which moves the warlock to the circle, facing as he
 * did, and, when he held Soulburn, uses it up and gives him 79438 (50% more speed for 8 s, "Soulburn: Movement speed
 * increased"). The snares the teleport removes are its own aura's, a mechanic immunity the engine already applies.
 */

namespace Warlock
{
    /// Registers the circle's rows on `registry`: the periodic-tick and aura-remove rows of 48018 and the after-cast
    /// row of 48020; answers 3, the rows registered.
    uint32 RegisterDemonicCircle(SpellHandlerRegistry& registry);

    /// Whether a warlock `distance` yards from his circle is within its reach `range`: the edge is within.
    bool DemonicCircleHolds(float distance, float range);

    /// The circle's reach in yards: the maximum range of Demonic Circle: Teleport's range row in the client's data; 0
    /// when the spell or its row is not held.
    float DemonicCircleRange();
}

#endif
