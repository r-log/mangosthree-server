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

#ifndef MANGOSSERVER_SPELLS_CLASSES_SHAMAN_ENHANCEMENT_IMPROVEDSHIELDS_H
#define MANGOSSERVER_SPELLS_CLASSES_SHAMAN_ENHANCEMENT_IMPROVEDSHIELDS_H

#include "spells/classes/shaman/Shaman.h"

/**
 * @file ImprovedShields.h
 * @brief Improved Shields (16261, 16290, 51881) on Water Shield's orb (52128): the leaves of ImprovedShields.cpp.
 *
 * The talent's effect 1 is an ADD_PCT_MODIFIER (5, 10, 15 percent), misc value 3 (SPELLMOD_EFFECT1), class mask word 1
 * 0x420, on the effect-0 value of Water Shield's family spells, the orb's included (its effect 0 is Lightning Shield's
 * damage). The orb's value is scaled (coefficient 1.712, 758.416 at level 85): the engine cuts it to 758 before
 * the percent and so gave 871 at rank 3, where the retail orbs are 872 (758.4 x 1.15 = 872.2). ImprovedShields.cpp
 * registers an effect-value row on the orb that takes the value UnitCombat::CalculateSpellDamage reckons on the unrounded base
 * (its exact out-parameter, the modifiers applied to a float) and cuts it once, at the end.
 */

namespace Shaman
{
    /// Registers the effect-value row of Water Shield's orb (52128) on `registry`; answers 1, the rows registered.
    uint32 RegisterImprovedShields(SpellHandlerRegistry& registry);

    /// The mana of an orb: `exactValue`, the orb's value with the talent's percent on the unrounded scaled base, cut to a
    /// whole point; `currentValue` (the engine's own) when the exact value is below one point, which is no value read.
    int32 WaterShieldOrbMana(float exactValue, int32 currentValue);
}

#endif
