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

#ifndef MANGOSSERVER_SPELLS_CLASSES_PRIEST_PRAYEROFHEALING_H
#define MANGOSSERVER_SPELLS_CLASSES_PRIEST_PRAYEROFHEALING_H

#include "spells/classes/priest/Priest.h"

/**
 * @file PrayerOfHealing.h
 * @brief Glyph of Prayer of Healing (55680): the heal over time it casts at each unit the priest's Prayer of Healing
 * heals: the leaf of PrayerOfHealing.cpp.
 *
 * PrayerOfHealing.cpp registers one proc row on the glyph's dummy aura: the priest casts 56161 at the unit healed,
 * triggered by the glyph, for half the glyph's percent of the heal (GlyphHealPoints), which the spell spreads over its
 * two ticks.
 */

namespace Priest
{
    /// Registers Glyph of Prayer of Healing's on-proc row on `registry`; answers 1, the rows registered.
    uint32 RegisterPrayerOfHealing(SpellHandlerRegistry& registry);

    /// The base point of the glyph's heal over time (56161): half of `percent` of `damage`, the fraction dropped (the
    /// glyph's 20 gives a tenth of the heal).
    int32 GlyphHealPoints(uint32 damage, int32 percent);
}

#endif
