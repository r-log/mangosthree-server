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

#ifndef MANGOSSERVER_SPELLS_CLASSES_DEATHKNIGHT_SCOURGESTRIKE_H
#define MANGOSSERVER_SPELLS_CLASSES_DEATHKNIGHT_SCOURGESTRIKE_H

#include "spells/classes/deathknight/DeathKnight.h"

/**
 * @file ScourgeStrike.h
 * @brief Scourge Strike's Shadow part.
 *
 * The weapon hit of 55090 is followed by a hit of Shadow (70890) for a share of it for each of the death knight's
 * diseases on the target: the damage as dealt, the part absorbed included. The glyph, the tier 8 set, his Shadow-only
 * damage bonuses and the target's magic vulnerability raise it, each once; what the weapon hit has already taken is not
 * taken again, resilience included. It rolls no miss, dodge, parry or block, its hit starts no procs, and its Fire of
 * tier 12 is ItemSpells.h's.
 */

namespace DeathKnight
{
    /// Registers the row of the weapon hit on `registry`; answers 1.
    uint32 RegisterScourgeStrike(SpellHandlerRegistry& registry);

    /// The Shadow part of a weapon hit of `hit` points (its absorbed part included): `share` percent for each of
    /// `diseases`, raised by the glyph and the tier 8 set (`glyph`, `tierEight`, percents) and by the two factors, to
    /// the nearest point.
    int32 ScourgeStrikeShadow(uint32 hit, uint32 diseases, int32 share, int32 glyph, int32 tierEight, float shadowDone,
                              float magicTaken);
}

#endif
