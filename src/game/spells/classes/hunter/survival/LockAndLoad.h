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

#ifndef MANGOSSERVER_SPELLS_CLASSES_HUNTER_SURVIVAL_LOCKANDLOAD_H
#define MANGOSSERVER_SPELLS_CLASSES_HUNTER_SURVIVAL_LOCKANDLOAD_H

#include "spells/classes/hunter/Hunter.h"

/**
 * @file LockAndLoad.h
 * @brief Lock and Load (56342, 56343) and T.N.T. (56333, 56336): the free Explosive Shots (56453).
 *
 * Lock and Load: a Freezing or Ice Trap that catches somebody, at the talent's chance (50 / 100). T.N.T.: each tick of
 * Immolation Trap, Explosive Trap and Black Arrow, on each target, at its chance (10 / 20). Every source shares one
 * pause of 10 s, the marker 67544. A proc puts 56453 on him anew (two charges, 12 s) and clears a running Explosive
 * Shot cooldown. LockAndLoad.cpp registers one proc row for each of the four ranks.
 */

namespace Hunter
{
    /// Whether the event is a trap that caught somebody: a Freezing Trap's hit (its aura on the unit), never the end of
    /// its cast, which comes for an immune walker too; for an Ice Trap any event: a ground aura's is the end of the cast.
    bool TrapCaught(bool freezingTrap, uint32 procEx);

    /// Registers the proc rows of the four talent ranks on `registry`; answers 4, the rows registered.
    uint32 RegisterLockAndLoad(SpellHandlerRegistry& registry);
}

#endif
