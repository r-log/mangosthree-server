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

#ifndef MANGOSSERVER_SPELLS_CLASSES_WARLOCK_EVERLASTINGAFFLICTION_H
#define MANGOSSERVER_SPELLS_CLASSES_WARLOCK_EVERLASTINGAFFLICTION_H

#include "spells/classes/warlock/Warlock.h"

/**
 * @file EverlastingAffliction.h
 * @brief Everlasting Affliction's refresh (47422): the leaves of EverlastingAffliction.cpp.
 *
 * The client's text of Everlasting Affliction (47201 to 47203) reads "your Drain Life, Drain Soul, and Haunt spells have
 * a $h% chance to reset the duration of your Corruption spell on the target". The talent's first effect triggers the
 * script spell 47422, which the warlock casts at the target; EverlastingAffliction.cpp registers one row, the
 * dummy-effect row of 47422: the warlock's Corruption (172) on the target takes AuraHandle::Refresh, which makes it last
 * its whole duration again after the tick that is due, as a re-application by the warlock does, and the effect ends
 * there. Drain Life's and Haunt's hits start the talent's proc through the world's proc row; each damaging tick of Drain
 * Soul rolls the talent's chance in DrainSoul.cpp (EverlastingChance of the rank he holds) and casts 47422 the same way.
 */

namespace Warlock
{
    /// Registers Everlasting Affliction's row on `registry`: the dummy-effect row of 47422; answers 1, the rows
    /// registered.
    uint32 RegisterEverlastingAffliction(SpellHandlerRegistry& registry);

    /// The highest rank of Everlasting Affliction `warlock` holds: 3, 2 or 1 for the passive aura of 47203, 47202 or
    /// 47201; 0 for none.
    uint32 EverlastingRank(Unit const& warlock);

    /// The percent chance of the refresh for `rank` (1 to 3): the proc chance of that rank's spell in the client's data
    /// (33, 66 and 100). 0 for rank 0, for a rank above 3 and for a rank the data lacks.
    int32 EverlastingChance(uint32 rank);
}

#endif
