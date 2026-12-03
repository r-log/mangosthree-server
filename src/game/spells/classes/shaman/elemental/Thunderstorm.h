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

#ifndef MANGOSSERVER_SPELLS_CLASSES_SHAMAN_ELEMENTAL_THUNDERSTORM_H
#define MANGOSSERVER_SPELLS_CLASSES_SHAMAN_ELEMENTAL_THUNDERSTORM_H

#include "spells/classes/shaman/Shaman.h"

/**
 * @file Thunderstorm.h
 * @brief Thunderstorm (51490), the Elemental talent spell, and the glyph that changes it: the leaves of Thunderstorm.cpp.
 *
 * The cast (45 s) damages the enemies within 10 yards of the shaman (effect 0), restores his mana (effect 1, 8 percent
 * of his maximum) and knocks those enemies back (effect 2). The 4.3.4 text of 51490 reads "reducing their movement
 * speed by $100955s1% for $100955d$?s62132[][ and knocking them back 20 yards]", and 100955's "Enemies knocked back by
 * the Shaman's Thunderstorm have their movement speed reduced by $s1% for $d.": each enemy the damage hits takes
 * Thunderstorm's slow (100955, 40 percent for 5 s), cast by the shaman. The Glyph of Thunderstorm (62132) "no longer
 * knocks enemies back or reduces their movement speed": with it held the knock-back is taken off each enemy's hit and
 * the slow is not cast. The glyph's mana half (+2 on effect 1) is the engine's.
 */

namespace Shaman
{
    /// Registers Thunderstorm's two rows on `registry`: the after-hit row (the slow) and the pre-hit row (the knock-back,
    /// effect 2) of 51490; answers 2, the rows registered.
    uint32 RegisterThunderstorm(SpellHandlerRegistry& registry);

    /// Whether an enemy the damage hit takes the slow: unless the shaman holds the glyph.
    bool ThunderstormSlows(bool glyph);

    /// Whether the enemies around the shaman are knocked back: unless he holds the glyph.
    bool ThunderstormKnocks(bool glyph);
}

#endif
