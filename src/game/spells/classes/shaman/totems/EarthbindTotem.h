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
#include "data/dbc/DBCEnums.h"

/**
 * @file EarthbindTotem.h
 * @brief Earthen Power (59566), the spell Earthbind Totem's pulses may cast (the talent Earthen Power, 51523 and 51524):
 * the number of snares it removes: the leaves of EarthbindTotem.cpp.
 *
 * 59566 holds one dispel-mechanic effect, Snare (mechanic 11), at the caster's allies within 10 yards, of value 1, which
 * Spell::EffectDispelMechanic reads as the number of holders it takes. The client's text of Earthen Power (59566)
 * says "remove all snare effects" and the talent's "remove all snare effects from you and nearby friendly targets"
 * (web answer A4: all, high), so EarthbindTotem.cpp registers an effect-value row on 59566 that makes the effect take
 * every snare. The cast of 59566 on Earthbind's pulse is a periodic-tick row on the totem's passive (6474, a periodic
 * trigger of the pulse 3600 every 3 seconds): when the totem's owner holds the talent (51523 at 50 percent, 51524 always)
 * the totem casts 59566 at itself, so the allies within 10 yards of the totem are freed (the totem is the caster).
 *
 * Earth's Grasp (51483, 51485) grants the totem a 50 / 100% chance to root the enemies around it for 5 seconds when it
 * is cast: the totem's second spell (creature_template_spells) is 64695, a root centred on its caster, cast once when the
 * totem is set down, and EarthbindTotem.cpp registers a check-cast row on it that rolls the held rank's chance.
 */

namespace Shaman
{
    /// Registers Earthbind Totem's effect-value row, Earth's Grasp's check-cast row and the periodic-tick row of the
    /// pulse (Earthen Power's chance) on `registry`; answers 3, the rows registered.
    uint32 RegisterEarthbindTotem(SpellHandlerRegistry& registry);

    /// Whether Earthbind Totem casts its root (64695) when it is set down: always for an owner who holds Earth's Grasp
    /// rank 2 (`rankTwo`); for rank 1 (`rankOne`) when `roll` (0 to 99, as irand(0, 99) rolls) is below the rank's
    /// chance `rankOnePercent`; never for an owner with neither.
    bool EarthsGraspRoots(bool rankOne, bool rankTwo, int32 roll, int32 rankOnePercent);

    /// Whether a pulse of Earthbind Totem casts Earthen Power (59566): always for an owner who holds the talent's rank 2
    /// (`rankTwo`); for rank 1 (`rankOne`) when `roll` (0 to 99, as irand(0, 99) rolls) is below the rank's chance
    /// `rankOnePercent`; never for an owner with neither.
    bool EarthenPowerPulses(bool rankOne, bool rankTwo, int32 roll, int32 rankOnePercent);

    /// The number of holders effect `effIndex` of Earthen Power (59566) takes: every holder (INT32_MAX) for effect 0;
    /// `value` (the effect's own) for any other index.
    int32 EarthenPowerDispelCount(SpellEffectIndex effIndex, int32 value);
}

#endif
