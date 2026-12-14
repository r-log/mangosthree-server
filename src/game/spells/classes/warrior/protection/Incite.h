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
 * lands. The row at the second effect keeps in the first script word of the aura's holder the game time (milliseconds)
 * at which the last 86627 it let through runs out: a critical before that time while he no longer holds 86627 is the
 * guaranteed one, which fails the proc and clears the word; any other critical lets the proc cast 86627 and sets the
 * word. The retail 4.3.4 sniff (build 15595, 2012-05-28) shows 86627 cast after Heroic Strike critical hits.
 */

namespace Warrior
{
    /// Registers the on-proc rows of the three ranks on `registry`; answers 3, the rows registered.
    uint32 RegisterIncite(SpellHandlerRegistry& registry);

    /// Incite, ranks 1 to 3.
    uint32 const INCITE_RANK_1 = 50685;
    uint32 const INCITE_RANK_2 = 50686;
    uint32 const INCITE_RANK_3 = 50687;

    /// The buff the proc casts: +200% critical strike chance on Heroic Strike, one charge.
    uint32 const INCITE_BUFF = 86627;

    /// The word of the holder that keeps the end of the last buff: `nowMs` plus the buff's `durationMs`, never 0 (0 is
    /// the word of a holder that let no buff through).
    int32 InciteWord(uint32 nowMs, int32 durationMs);

    /// Whether a critical at game time `nowMs` is the guaranteed one: the word `word` is set and its time not yet
    /// reached (compared as a signed distance, so that the millisecond clock may wrap), and `holdsBuff` is false (he
    /// holds no 86627 any more).
    bool InciteIsGuaranteed(int32 word, uint32 nowMs, bool holdsBuff);
}

#endif
