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

#ifndef MANGOSSERVER_SPELLS_CLASSES_WARLOCK_CURSEOFEXHAUSTION_H
#define MANGOSSERVER_SPELLS_CLASSES_WARLOCK_CURSEOFEXHAUSTION_H

#include "spells/classes/warlock/Warlock.h"

/**
 * @file CurseOfExhaustion.h
 * @brief Curse of Exhaustion (18223) on a player: the leaves of CurseOfExhaustion.cpp.
 *
 * Curse of Exhaustion lasts 30,000 ms (30 s) in the 4.3.4 client data. The retail 4.3.4 sniff (build 15595,
 * 2012-05-28) shows its holder with a whole duration of 10,000 ms in both captures that show it on a player
 * (packets 116472 and 148055), each cast by a player. CurseOfExhaustion.cpp registers one row, the aura-apply row of
 * 18223: once the holder stands on a player or on a player's pet and a player (or a unit a player owns or charms)
 * cast it, it is cut to 10,000 ms (10 s) of time left and of whole duration (AuraHandle::Shorten), as the client is
 * shown a debuff cut short; with any other pairing (a creature's curse, any other target) it keeps the spell's time,
 * as the engine's own cut of a spell's time between players left it. The spec waves add the talents' rows that touch
 * this spell to this file.
 */

namespace Warlock
{
    /// Registers Curse of Exhaustion's row on `registry`: the aura-apply row of 18223; answers 1, the rows
    /// registered.
    uint32 RegisterCurseOfExhaustion(SpellHandlerRegistry& registry);

    /// The time Curse of Exhaustion lasts on a player or on a player's pet: 10,000 ms, the sniff's whole duration.
    int32 CurseOfExhaustionPlayerMs();

    /// The milliseconds to take off a holder of Curse of Exhaustion that has `left` ms left, on a player or on a
    /// player's pet, so that CurseOfExhaustionPlayerMs is what is left: `left` less that time; 0 when it has
    /// no more than that left, and for a holder that does not run out (`left` below 0).
    int32 CurseOfExhaustionCut(int32 left);
}

#endif
