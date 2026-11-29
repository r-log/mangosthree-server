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

#ifndef MANGOSSERVER_SPELLS_CLASSES_WARLOCK_CURSEOFTONGUES_H
#define MANGOSSERVER_SPELLS_CLASSES_WARLOCK_CURSEOFTONGUES_H

#include "spells/classes/warlock/Warlock.h"

/**
 * @file CurseOfTongues.h
 * @brief Curse of Tongues (1714) on a player: the leaves of CurseOfTongues.cpp.
 *
 * Curse of Tongues lasts 30,000 ms (30 s) in the 4.3.4 client data. The retail 4.3.4 sniff (build 15595,
 * 2012-05-28) shows its holder with a whole duration of 12,000 ms in all three captures that show it on a player
 * (packets 53561, 131380 and 188576), each cast by a player. CurseOfTongues.cpp registers one row, the aura-apply row
 * of 1714: once the holder stands on a player or on a player's pet and a player (or a unit a player owns or charms)
 * cast it, it is cut to 12,000 ms (12 s) of time left and of whole duration (AuraHandle::Shorten), as the client is
 * shown a debuff cut short; with any other pairing (a creature's curse, any other target) it keeps the spell's time,
 * as the engine's own cut of a spell's time between players left it. The spec waves add the talents' rows that touch
 * this spell to this file.
 *
 * Between two players the engine's limit-only diminishing group used to cut this curse to 8 s: a family rule that named
 * no other player spell. The curse is out of that group (GetDiminishingReturnsGroupForSpell), so its time on a
 * player is this row's.
 */

namespace Warlock
{
    /// Registers Curse of Tongues's row on `registry`: the aura-apply row of 1714; answers 1, the rows
    /// registered.
    uint32 RegisterCurseOfTongues(SpellHandlerRegistry& registry);

    /// The time Curse of Tongues lasts on a player or on a player's pet: 12,000 ms, the sniff's whole duration.
    int32 CurseOfTonguesPlayerMs();

    /// The milliseconds to take off a holder of Curse of Tongues that has `left` ms left, on a player or on a
    /// player's pet, so that CurseOfTonguesPlayerMs is what is left: `left` less that time; 0 when it has
    /// no more than that left, and for a holder that does not run out (`left` below 0).
    int32 CurseOfTonguesCut(int32 left);
}

#endif
