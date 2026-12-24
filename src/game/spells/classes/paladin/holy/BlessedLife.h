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

#ifndef MANGOSSERVER_SPELLS_CLASSES_PALADIN_HOLY_BLESSEDLIFE_H
#define MANGOSSERVER_SPELLS_CLASSES_PALADIN_HOLY_BLESSEDLIFE_H

#include "spells/classes/paladin/Paladin.h"

/**
 * @file BlessedLife.h
 * @brief Blessed Life (31828, 31829, Holy): the leaf of BlessedLife.cpp.
 *
 * The client's text reads "You have a chance to gain a charge of Holy Power whenever you take direct damage. This
 * effect cannot occur more than once every 8 seconds." The aura (PROC_TRIGGER_SPELL of 89023, chance 50 and 100
 * percent) names the events a hit taken makes (flags 0x222A8: melee, ranged and spell hits, none of them periodic) and
 * a class mask that refuses the class spells that hit him. A check row answers for the whole event: a hit that dealt
 * damage or had an absorb take it, a white swing included, and never a tick. 89023 energizes the Holy Power and is
 * refused by itself while the server's 32733 (8 seconds) stands, so no cooldown is added here.
 */

namespace Paladin
{
    /// Registers Blessed Life's check-proc row on both ranks on `registry`; answers 2, the rows registered.
    uint32 RegisterBlessedLife(SpellHandlerRegistry& registry);

    /// Whether a hit taken starts the talent: `damage` and `absorbed` (the part an absorb took) add to more than 0 and
    /// `procFlag` holds no periodic flag. A swing and a spell hit alike.
    bool BlessedLifeTakes(uint32 procFlag, uint32 damage, uint32 absorbed);
}

#endif
