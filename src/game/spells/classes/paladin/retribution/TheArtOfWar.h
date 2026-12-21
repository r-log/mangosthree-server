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

#ifndef MANGOSSERVER_SPELLS_CLASSES_PALADIN_RETRIBUTION_THEARTOFWAR_H
#define MANGOSSERVER_SPELLS_CLASSES_PALADIN_RETRIBUTION_THEARTOFWAR_H

#include "spells/classes/paladin/Paladin.h"

#include <vector>

/**
 * @file TheArtOfWar.h
 * @brief The Art of War (the Retribution talent, ranks 53486, 53488 and 87138): the leaves of TheArtOfWar.cpp.
 *
 * The talent's proc rolls 7, 14 or 20 percent on a landed auto-attack of the paladin (the client's own proc data, once
 * the old critical-only row of the world database is gone) and casts the buff 59578: his next Exorcism is instant,
 * free and deals 100 percent more damage. The client sends a second buff with it, 96287 (+100 percent on the damage
 * over time of Exorcism), which no talent rank names: TheArtOfWar.cpp registers an apply row on 59578 that casts it
 * beside the buff, for the buff's caster, with no triggering spell. The glyph's damage over time of Exorcism is set
 * from the dealt hit after it (holy/Exorcism.cpp), which already holds the buff's doubling, so 96287 doubles nothing
 * twice. The buff is spent by the Exorcism that uses it; its companion stands for its own 15 seconds. A check-proc row
 * on 59578 keeps a spell with no class options (a racial, a mount, an item's spell) from spending the buff's charge,
 * which the engine's class-mask test would let it spend.
 */

namespace Paladin
{
    /// Registers The Art of War's apply and check-proc rows (59578) on `registry`; answers 2, the rows registered.
    uint32 RegisterTheArtOfWar(SpellHandlerRegistry& registry);

    /// Whether an event of `procSpell` may go on to spend the buff's charge: a melee event (NULL) and a spell with
    /// class options may (the engine's class-mask test then decides), a spell with no class options may not.
    bool TheArtOfWarSpendsOn(SpellEntry const* procSpell);

    /// The spells the buff 59578 casts at the paladin beside itself when it lands, in order: the hidden companion
    /// 96287.
    std::vector<uint32> TheArtOfWarCasts();
}

#endif
