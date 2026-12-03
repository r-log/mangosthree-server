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

#ifndef MANGOSSERVER_SPELLS_CLASSES_SHAMAN_TOTEMS_EARTHBINDTOTEM_H
#define MANGOSSERVER_SPELLS_CLASSES_SHAMAN_TOTEMS_EARTHBINDTOTEM_H

#include "spells/classes/shaman/Shaman.h"

/**
 * @file EarthbindTotem.h
 * @brief Earthen Power (59566), the spell Earthbind Totem's pulses may cast (the talent Earthen Power, 51523 and 51524):
 * the number of snares it removes: the leaves of EarthbindTotem.cpp.
 *
 * 59566 holds one dispel-mechanic effect, Snare (mechanic 11), at the caster's allies within 10 yards, of value 1, which
 * Spell::EffectDispelMechanic reads as the number of holders it takes. The client's text of Earthen Power (59566)
 * says "remove all snare effects" and the talent's "remove all snare effects from you and nearby friendly targets"
 * (web answer A4: all, high), so EarthbindTotem.cpp registers an effect-value row on 59566 that makes the effect take
 * every snare. The cast of 59566 on Earthbind's pulse (the talent's chance, 51523's proc) is the Enhancement wave's, which
 * adds its row beside this one.
 */

namespace Shaman
{
    /// Registers Earthbind Totem's effect-value row on `registry`; answers 1, the rows registered.
    uint32 RegisterEarthbindTotem(SpellHandlerRegistry& registry);

    /// The number of holders effect `effIndex` of Earthen Power (59566) takes: every holder (INT32_MAX) for effect 0;
    /// `value` (the effect's own) for any other index.
    int32 EarthenPowerDispelCount(SpellEffectIndex effIndex, int32 value);
}

#endif
