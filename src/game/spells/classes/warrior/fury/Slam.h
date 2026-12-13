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

#ifndef MANGOSSERVER_SPELLS_CLASSES_WARRIOR_SLAM_H
#define MANGOSSERVER_SPELLS_CLASSES_WARRIOR_SLAM_H

#include "spells/classes/warrior/Warrior.h"

/**
 * @file Slam.h
 * @brief What Slam casts when it lands: the leaf of Slam.cpp.
 *
 * Slam (1464) is a dummy effect at its target, with the value its level scaling gives (the client's data: 32 and a
 * coefficient of 0.383, a 1.5 second cast). Slam.cpp registers one row, at the dummy-effect hook of 1464: the caster
 * casts Slam (50782), the hit that holds the damage (145 percent of the weapon with a scaled 250 on top), at the cast's
 * target, triggered, with the dummy's value as its first effect, and the effect ends. The client's log shows only the
 * hit, never the dummy cast.
 */

namespace Warrior
{
    /// Registers Slam's row on `registry`; answers 1, the rows registered.
    uint32 RegisterSlam(SpellHandlerRegistry& registry);

    /// Slam, the dummy cast.
    uint32 const SLAM = 1464;
    /// Slam, the hit the dummy effect casts.
    uint32 const SLAM_HIT = 50782;
}

#endif
