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

#ifndef MANGOSSERVER_SPELLS_CLASSES_DEATHKNIGHT_DEATHGRIP_H
#define MANGOSSERVER_SPELLS_CLASSES_DEATHKNIGHT_DEATHGRIP_H

#include "spells/classes/deathknight/DeathKnight.h"

/**
 * @file DeathGrip.h
 * @brief Death Grip: the ids and leaves of DeathGrip.cpp.
 *
 * Death Grip (49576) casts 49560 at its target, whose dummy effect makes the target jump (49575, named by that effect)
 * to a point in front of the death knight. A creature immune to the pull is taunted all the same (51399, the taunt
 * without the pull). Glyph of Resilient Grip (59309) gives Death Grip back when it fails because the target is immune:
 * to the grip or its pull, by mechanic or by school, a player too.
 */

namespace DeathKnight
{
    /// Registers Death Grip's two dummy-effect rows and its after-cast row; answers 3.
    uint32 RegisterDeathGrip(SpellHandlerRegistry& registry);

    uint32 const DEATH_GRIP = 49576;
    uint32 const DEATH_GRIP_PULL = 49560;
    uint32 const DEATH_GRIP_JUMP = 49575;
    uint32 const DEATH_GRIP_TAUNT = 51399;
    uint32 const GLYPH_OF_RESILIENT_GRIP = 59309;
}

#endif
