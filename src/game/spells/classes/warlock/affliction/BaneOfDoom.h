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

#ifndef MANGOSSERVER_SPELLS_CLASSES_WARLOCK_BANEOFDOOM_H
#define MANGOSSERVER_SPELLS_CLASSES_WARLOCK_BANEOFDOOM_H

#include "spells/classes/warlock/Warlock.h"

/**
 * @file BaneOfDoom.h
 * @brief Bane of Doom's Ebon Imp (603 and 18662): the leaves of BaneOfDoom.cpp.
 *
 * The 4.3.4 client data's text of Bane of Doom reads "When Bane of Doom deals damage, it has a $s2% chance to summon a
 * Demon guardian": its second effect holds the 20, and the guardian is the summon spell 18662, an Ebon Imp (creature
 * 50675) that stands for 15 s. BaneOfDoom.cpp registers two rows. The periodic-tick row of 603 rolls that chance at
 * each tick of the damage effect (every 15 s) and, when it hits, casts the summon at the position of the bane's
 * target, triggered by the bane, as a cast of the warlock's own. The select-targets row of 18662 gives the summon's
 * effect its target: the summon's target mode (a destination at the cast's unit target) fills no unit for a cast
 * aimed at a point, and an effect with no unit target is never handled, so the effect takes the warlock, whose
 * position it does not use; the imp stands at the point the cast carries. The imp's own numbers (4.1.0 made it scale
 * with its warlock) are not given here.
 */

namespace Warlock
{
    /// Registers Bane of Doom's rows on `registry`: the periodic-tick row of 603 and the select-targets row of 18662;
    /// answers 2, the rows registered.
    uint32 RegisterBaneOfDoom(SpellHandlerRegistry& registry);

    /// Whether a tick of Bane of Doom summons the imp: `roll`, a draw of 0 to 99, is below `chance`, the percent the
    /// warlock holds for effect 1 of Bane of Doom (20, or 30 / 40 / 50 with Impending Doom). A chance of 100 or more
    /// always does, a chance of 0 or less never.
    bool BaneOfDoomSummons(int32 chance, int32 roll);
}

#endif
