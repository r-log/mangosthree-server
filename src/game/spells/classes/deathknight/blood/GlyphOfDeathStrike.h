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

#ifndef MANGOSSERVER_SPELLS_CLASSES_DEATHKNIGHT_GLYPHOFDEATHSTRIKE_H
#define MANGOSSERVER_SPELLS_CLASSES_DEATHKNIGHT_GLYPHOFDEATHSTRIKE_H

#include "spells/classes/deathknight/DeathKnight.h"

/**
 * @file GlyphOfDeathStrike.h
 * @brief Glyph of Death Strike (59336): Death Strike hits harder for the runic power the knight holds.
 *
 * The glyph's effect 0 holds the percent gained for every 5 runic power (2), effect 1 the most it gives (40). Runic
 * power is read at the hit, what the strike itself has gained by then included, and is not spent.
 * GlyphOfDeathStrike.cpp registers a done-damage row on Death Strike (49998) and on its off-hand strike (66188).
 */

namespace DeathKnight
{
    /// Registers the two done-damage rows on `registry`; answers 2, the rows registered.
    uint32 RegisterGlyphOfDeathStrike(SpellHandlerRegistry& registry);

    /// The multiplier for `tenths` of a unit of runic power: `step` percent for each 50 tenths, at most `cap` percent.
    float GlyphOfDeathStrikeMultiplier(uint32 tenths, int32 step, int32 cap);
}

#endif
