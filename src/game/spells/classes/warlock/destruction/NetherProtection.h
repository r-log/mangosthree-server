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

#ifndef MANGOSSERVER_SPELLS_CLASSES_WARLOCK_NETHERPROTECTION_H
#define MANGOSSERVER_SPELLS_CLASSES_WARLOCK_NETHERPROTECTION_H

#include "spells/classes/warlock/Warlock.h"

/**
 * @file NetherProtection.h
 * @brief Nether Protection (30299, 30301): the leaves of NetherProtection.cpp.
 *
 * The client's text of Nether Protection reads "When you absorb damage through Shadow Ward, Nether Ward or other
 * effects, you gain Nether Protection, reducing all damage by that spell school by $30299s1% for $54370d": the talent's
 * aura is a dummy aura on the warlock whose first effect holds the percent (15 for the first rank, 30 for the second),
 * and the buffs are six spells of 12 seconds, one for each school (54370 Holy, 54371 Fire, 54372 Frost, 54373 Arcane,
 * 54374 Shadow, 54375 Nature), each a damage-taken aura of -15 for the school it names. The talent's proc flags are every
 * damage taken, its chance 50 for the first rank (the client's data gives the second rank no chance; the world's proc row
 * of the first rank is read by the second, as every higher rank reads its first rank's, and carries the hit kinds that
 * let a hit absorbed in full reach it). NetherProtection.cpp registers a check-proc row, which lets through only a hit
 * whose damage the warlock's absorbs took some of (the hit itself may have been absorbed whole), and an on-proc row,
 * which casts the buff of the first school of the hit's spell at the warlock with the rank's percent as its points.
 */

namespace Warlock
{
    /// Registers Nether Protection's rows on `registry`: the check-proc and on-proc rows of 30299 and 30301; answers 4,
    /// the rows registered.
    uint32 RegisterNetherProtection(SpellHandlerRegistry& registry);

    /// The buff of the first school in `schoolMask` (the lowest school bit): 54370 for Holy, 54371 for Fire, 54372 for
    /// Frost, 54373 for Arcane, 54374 for Shadow, 54375 for Nature; 0 for a physical first school and for no school.
    uint32 NetherProtectionBuff(uint32 schoolMask);

    /// Whether a hit gives the warlock Nether Protection: his absorbs took part of its damage (`absorbed` above 0).
    bool NetherProtectionTakes(uint32 absorbed);
}

#endif
