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

#ifndef MANGOSSERVER_SPELLS_CLASSES_WARLOCK_FELFLAME_H
#define MANGOSSERVER_SPELLS_CLASSES_WARLOCK_FELFLAME_H

#include "spells/classes/warlock/Warlock.h"

/**
 * @file FelFlame.h
 * @brief Fel Flame's lengthening of the warlock's Immolate and Unstable Affliction: the leaves of FelFlame.cpp.
 *
 * The client's text of Fel Flame reads "Deals $s1 Shadowflame damage to an enemy target, increasing the duration of
 * Immolate or Unstable Affliction by $s2 sec": the second effect, a script effect, holds the seconds (6). The retail
 * 4.3.4 sniff (build 15595, 2012-05-28) shows the holders sent again after a Fel Flame (packets 114614, 15,025 ms,
 * and 87652, 14,554 ms). FelFlame.cpp registers one row, the after-hit row of 77799: after
 * the damage, the warlock's own Immolate (348) and Unstable Affliction (30108) on the target, whichever he has, are
 * each lengthened by those seconds (AuraHandle::Prolong), up to their whole duration (15 s) plus the time to their
 * next tick, so the tick due past the whole duration is kept (the same packets: 15,025 and 14,554 ms).
 */

namespace Warlock
{
    /// Registers Fel Flame's row on `registry`: the after-hit row of 77799; answers 1, the rows registered.
    uint32 RegisterFelFlame(SpellHandlerRegistry& registry);

    /// The milliseconds Fel Flame adds to each holder: `seconds`, the value of the spell's second effect, in
    /// milliseconds; 0 for a value of 0 or less.
    int32 FelFlameMilliseconds(int32 seconds);
}

#endif
