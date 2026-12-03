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

#ifndef MANGOSSERVER_SPELLS_CLASSES_SHAMAN_ENHANCEMENT_SUMMONEARTHELEMENTAL_H
#define MANGOSSERVER_SPELLS_CLASSES_SHAMAN_ENHANCEMENT_SUMMONEARTHELEMENTAL_H

#include "spells/classes/shaman/Shaman.h"

/**
 * @file SummonEarthElemental.h
 * @brief Earth Elemental Totem (2062) calls the Greater Earth Elemental: the leaves of SummonEarthElemental.cpp.
 *
 * The totem spell summons the totem (creature 15430) and nothing else; the Greater Earth Elemental (creature 15352) is
 * made by 33663 (effect 2: summon, summon properties 61, a guardian, 180 s), which the client's data gives no caster.
 * The shaman casts it himself, at himself and triggered, at the end of his totem spell's cast, as SummonFireElemental.cpp
 * does for the fire one: the elemental is a guardian of his. The totem's own creature_template_spells row (3.3.5's spell
 * 19704, which summoned a level 54 elemental) is gone (DB-SW1). 33663's first effect triggers 32184, which the client's
 * data lacks: each summon logs an unknown-spell line. The elemental stays with the totem and leaves with it
 * (EarthElemental.h).
 */

namespace Shaman
{
    /// Earth Elemental Totem: 120 s, a 600 s cooldown; effect 0 summons creature 15430 in the earth slot.
    uint32 const EARTH_ELEMENTAL_TOTEM_SPELL = 2062;

    /// The summon of the Greater Earth Elemental: creature 15352, for 180 s.
    uint32 const SUMMON_EARTH_ELEMENTAL_SPELL = 33663;

    /// Registers the after-cast row of Earth Elemental Totem (2062) on `registry`: the shaman casts 33663 at himself,
    /// triggered. Answers 1, the rows registered.
    uint32 RegisterSummonEarthElemental(SpellHandlerRegistry& registry);
}

#endif
