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

#ifndef MANGOSSERVER_SPELLS_CLASSES_WARLOCK_IMPROVEDSOULFIRE_H
#define MANGOSSERVER_SPELLS_CLASSES_WARLOCK_IMPROVEDSOULFIRE_H

#include "spells/classes/warlock/Warlock.h"

/**
 * @file ImprovedSoulFire.h
 * @brief Improved Soul Fire (18119, 18120): the leaves of ImprovedSoulFire.cpp.
 *
 * The client's text of Improved Soul Fire reads "Increases your Fire and Shadow damage done by $s1% for $85383d after you
 * deal damage with Soul Fire": the talent's one effect is a dummy aura holding the percent (4 and 8) with a proc chance
 * of 50 and 100, and the buff is the spell 85383 (a damage-done percent in its first effect on the Fire and Shadow
 * schools, 20 seconds). The world's proc row (spell_proc_event, entry 18119, the second rank takes it) names Soul Fire's
 * hit, so the engine rolls the chance and reaches the aura for each hit of it. ImprovedSoulFire.cpp registers one row, the
 * on-proc row of both ranks at the aura's first effect: it casts 85383 at the warlock, with the aura's value as the points
 * of its one effect. The spell 85385, a second spell of the same name that the data holds, is not cast: its text reads
 * "Designer Note: The only purpose of this aura is to mark a player who just cast Improved Soul Fire", a marker the engine
 * never reads. Before the row the aura reached the engine's dummy handler, which casts nothing for it.
 */

namespace Warlock
{
    /// Registers Improved Soul Fire's row on `registry`: the on-proc row of 18119 and 18120; answers 2, the rows
    /// registered.
    uint32 RegisterImprovedSoulFire(SpellHandlerRegistry& registry);
}

#endif
