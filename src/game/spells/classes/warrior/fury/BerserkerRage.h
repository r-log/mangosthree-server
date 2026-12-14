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

#ifndef MANGOSSERVER_SPELLS_CLASSES_WARRIOR_BERSERKERRAGE_H
#define MANGOSSERVER_SPELLS_CLASSES_WARRIOR_BERSERKERRAGE_H

#include "spells/classes/warrior/Warrior.h"

/**
 * @file BerserkerRage.h
 * @brief Berserker Rage and its glyph: the ids of BerserkerRage.cpp.
 *
 * Glyph of Berserker Rage (58096) says Berserker Rage generates the rage of 23690 when used; 23690 is an energize of 50
 * internal units (5 rage). BerserkerRage.cpp registers two rows on Berserker Rage (18499). The after-cast row: a
 * warrior who holds the glyph casts 23690 at himself, triggered. The glyph's aura never procs (its mask fits only
 * Bloodrage), so this row is the whole glyph. Retail 4.3.4 sniff (build 15595, 2012-05-28): 23690 follows 14 of 16
 * Berserker Rages. The cast-check row: Berserker Rage is an Enrage (dispel type 9), and while Enraged Regeneration
 * heals him no new Enrage effect may be gained (fury/EnragedRegeneration.h), so the cast is refused with "can't do
 * that right now".
 */

namespace Warrior
{
    /// Registers Berserker Rage's two rows on `registry`; answers 2, the rows registered.
    uint32 RegisterBerserkerRage(SpellHandlerRegistry& registry);

    /// Berserker Rage.
    uint32 const BERSERKER_RAGE = 18499;

    /// Glyph of Berserker Rage.
    uint32 const GLYPH_OF_BERSERKER_RAGE = 58096;

    /// The energize the glyph casts, 50 internal units of rage.
    uint32 const BERSERKER_RAGE_ENERGIZE = 23690;
}

#endif
