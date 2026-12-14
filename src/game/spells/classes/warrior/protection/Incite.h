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

#ifndef MANGOSSERVER_SPELLS_CLASSES_WARRIOR_INCITE_H
#define MANGOSSERVER_SPELLS_CLASSES_WARRIOR_INCITE_H

#include "spells/classes/warrior/Warrior.h"

/**
 * @file Incite.h
 * @brief Incite's guaranteed critical: the leaves of Incite.cpp.
 *
 * The 4.3.4 client's text of Incite (50685, 50686, 50687) reads "... and gives your Heroic Strike criticals a $h%
 * chance to cause the next Heroic Strike to also be a critical strike. These guaranteed criticals cannot re-trigger the
 * Incite effect." The proc (aura 42 at the second effect, casting 86627: +200% critical strike chance on Heroic Strike,
 * one charge, 10 seconds) runs for every critical of Heroic Strike, the guaranteed one included. The charge is spent at
 * Heroic Strike's cast end, before its hit, so the proc finds no 86627 on the warrior when the guaranteed critical
 * lands. Two rows keep that apart. The row on 86627 (its first effect) runs at the cast end that spends the charge:
 * when that cast is Heroic Strike's it stamps the game time (milliseconds) into the first script word of the warrior's
 * Incite holder, and the engine drops the charge. The row at the second effect of Incite fails a critical whose game
 * time equals the stamp (Heroic Strike's cast end and hit run in one Spell::cast, so one game time) and clears the
 * stamp at every critical; any other critical lets the proc cast 86627. A stamp left by a guaranteed critical that
 * lost its roll, or by a Heroic Strike that was dodged, parried or missed, matches no later Heroic Strike (its
 * category cooldown is 3 seconds); a charge spent by another spell stamps nothing. The retail 4.3.4 sniff (build
 * 15595, 2012-05-28) shows 86627 cast after Heroic Strike critical hits.
 */

namespace Warrior
{
    /// Registers the on-proc rows of the three ranks and of 86627 on `registry`; answers 4, the rows registered.
    uint32 RegisterIncite(SpellHandlerRegistry& registry);

    /// Incite, ranks 1 to 3.
    uint32 const INCITE_RANK_1 = 50685;
    uint32 const INCITE_RANK_2 = 50686;
    uint32 const INCITE_RANK_3 = 50687;

    /// The buff the proc casts: +200% critical strike chance on Heroic Strike, one charge.
    uint32 const INCITE_BUFF = 86627;

    /// Heroic Strike, the spell whose cast end a stamp is made at.
    uint32 const HEROIC_STRIKE = 78;

    /// The stamp of a cast end at game time `nowMs`: the time itself, never 0 (0 is the word of a holder
    /// with no stamp).
    int32 InciteStamp(uint32 nowMs);

    /// Whether a critical at game time `nowMs` is the guaranteed one: the word `stamp` is set and is the stamp of
    /// `nowMs`.
    bool InciteIsGuaranteed(int32 stamp, uint32 nowMs);
}

#endif
