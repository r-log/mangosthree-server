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

#ifndef MANGOSSERVER_SPELLS_CLASSES_PALADIN_HOLY_DENOUNCE_H
#define MANGOSSERVER_SPELLS_CLASSES_PALADIN_HOLY_DENOUNCE_H

#include "spells/classes/paladin/Paladin.h"

/**
 * @file Denounce.h
 * @brief Denounce (31825, 85510, Holy): the leaf of Denounce.cpp.
 *
 * The client's text reads "you have a $h% chance to cause the Denounce effect on the targets of your Exorcism. The
 * Denounce effect prevents targets from causing critical effects for the next $85509d." The aura (PROC_TRIGGER_SPELL
 * of 85509, chance 50 and 100 percent) names a class mask of word 0 = 0x1020, which Exorcism's class mask (word 1 =
 * 2) does not hold, so without a row Exorcism never starts it. A check row names the one event that counts: a hit of
 * Exorcism (879) that landed, normal or critical, and not a tick of the glyph's damage over time; an answer of true
 * skips the mask. 85509 (aura 290 at -100 on the crits its holder deals, 6 seconds, no roll) is cast on the target of
 * the proc.
 */

namespace Paladin
{
    /// Registers Denounce's check-proc row on both ranks on `registry`; answers 2, the rows registered.
    uint32 RegisterDenounce(SpellHandlerRegistry& registry);

    /// Whether an event starts the talent: the spell of the event is Exorcism (`procSpellId` 879), `procEx` holds a
    /// normal or a critical hit (a miss, a dodge, a resist or an immunity does not) and `procFlag` holds no periodic
    /// flag.
    bool DenounceTakes(uint32 procSpellId, uint32 procFlag, uint32 procEx);
}

#endif
