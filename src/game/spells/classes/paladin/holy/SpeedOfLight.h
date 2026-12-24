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

#ifndef MANGOSSERVER_SPELLS_CLASSES_PALADIN_HOLY_SPEEDOFLIGHT_H
#define MANGOSSERVER_SPELLS_CLASSES_PALADIN_HOLY_SPEEDOFLIGHT_H

#include "spells/classes/paladin/Paladin.h"

/**
 * @file SpeedOfLight.h
 * @brief Speed of Light (85495, 85498, 85499, Holy): the leaf of SpeedOfLight.cpp.
 *
 * The client's text reads "Grants $s1% spell haste. In addition, casting Divine Protection increases your movement
 * speed by $s2% for $85497d." The first effect is the haste (the passive aura); the second, a dummy, holds the speed
 * in percent: 20, 40 or 60. An after-cast row on Divine Protection (498) casts 85497 (aura 31, 4 seconds, base 1) at
 * the caster with that amount as its base points. Only 498 does it: Divine Shield (642), Holy Shock and Holy Radiance
 * do not.
 */

namespace Paladin
{
    /// Registers Speed of Light's after-cast row on 498 on `registry`; answers 1, the row registered.
    uint32 RegisterSpeedOfLight(SpellHandlerRegistry& registry);

    /// The base points 85497 is cast with: the rank's `amount` (the second effect's 20, 40 or 60); 0 for an amount
    /// below 0, which casts nothing.
    int32 SpeedOfLightPoints(int32 amount);
}

#endif
