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

#ifndef MANGOSSERVER_SPELLS_CLASSES_DEATHKNIGHT_STRANGULATE_H
#define MANGOSSERVER_SPELLS_CLASSES_DEATHKNIGHT_STRANGULATE_H

#include "spells/classes/deathknight/DeathKnight.h"

/**
 * @file Strangulate.h
 * @brief Strangulate and its glyph: the ids and leaves of Strangulate.cpp.
 *
 * Strangulate (47476) silences its target, and its text adds that a non-player victim's spellcasting is also
 * interrupted for the duration of 32747. The glyph (58618) makes the silence longer by its amount when the target was
 * casting. Strangulate.cpp registers a row before the hit, which looks whether the target is casting something an
 * interrupt stops, casts 32747 at a casting creature and writes the answer into the glyph's script word, and a row at
 * the silence's apply, which lengthens it when that word says so. The extra is scaled with the silence's duration, so
 * diminishing returns shorten it with the rest.
 */

namespace DeathKnight
{
    /// Registers the hit row and the apply row of Strangulate on `registry`; answers 2, the rows registered.
    uint32 RegisterStrangulate(SpellHandlerRegistry& registry);

    /// Strangulate, the interrupt its text names, and Glyph of Strangulate.
    uint32 const STRANGULATE = 47476;
    uint32 const STRANGULATE_INTERRUPT = 32747;
    uint32 const GLYPH_OF_STRANGULATE = 58618;

    /// The milliseconds the glyph's `glyphMs` adds to a silence that lasts `maxMs` of its client `baseMs`; 0 when the
    /// client duration is not positive.
    int32 StrangulateExtraMs(int32 glyphMs, int32 maxMs, int32 baseMs);
}

#endif
