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

#ifndef MANGOSSERVER_SPELLS_CLASSES_MAGE_FROST_IMPROVEDFREEZE_H
#define MANGOSSERVER_SPELLS_CLASSES_MAGE_FROST_IMPROVEDFREEZE_H

#include "spells/classes/mage/Mage.h"

#include <functional>

/**
 * @file ImprovedFreeze.h
 * @brief The leaves ImprovedFreeze.cpp defines for the files and tests that call them.
 */

namespace Mage
{
    /// The chance, in percent, that a Water Elemental's Freeze grants its mage Fingers of Frost for a mage who knows
    /// `talentSpell` (Improved Freeze, 86259, 86260 or 86314): that spell's effect 0 value (33, 66, 100); 0 for any
    /// other spell, or when the spell store lacks it. Defined in ImprovedFreeze.cpp.
    int32 ImprovedFreezeChance(uint32 talentSpell);

    /// The Fingers of Frost charges one cast of a Water Elemental's Freeze grants its mage at Improved Freeze's
    /// `chance`: two when the cast hit one or more enemies (`enemiesHit`) and `roll`, asked once for the whole cast
    /// with `chance`, passes; none otherwise. `roll` is not asked for a cast that hit no enemy or a chance of 0 or
    /// less. Defined in ImprovedFreeze.cpp.
    uint32 ImprovedFreezeCharges(uint32 enemiesHit, int32 chance, std::function<bool(int32)> const& roll);
}

#endif
