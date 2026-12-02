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

#ifndef MANGOSSERVER_SPELLS_CLASSES_MAGE_FIRE_PYROMANIAC_H
#define MANGOSSERVER_SPELLS_CLASSES_MAGE_FIRE_PYROMANIAC_H

#include "spells/classes/mage/Mage.h"

/**
 * @file Pyromaniac.h
 * @brief The leaves Pyromaniac.cpp defines for the files and tests that call them.
 */

namespace Mage
{
    /// Whether a holder of `spellId` is periodic Fire damage that counts its target for Pyromaniac: Pyroblast (11366,
    /// 92315), Living Bomb (44457), Ignite (12654), Combustion (83853), Flamestrike (2120) and Frostfire Bolt (44614).
    /// Defined in Pyromaniac.cpp.
    bool PyromaniacCounts(uint32 spellId);

    /// Whether a holder of `spellId` on an enemy makes it burn for Pyromaniac, given whether the holder holds a
    /// periodic damage effect: a DoT PyromaniacCounts names, but Frostfire Bolt (44614) only with its periodic damage,
    /// which Glyph of Frostfire keeps and which the bolt loses without the glyph. Defined in Pyromaniac.cpp.
    bool PyromaniacBurns(uint32 spellId, bool holdsPeriodicDamage);

    /// Whether Pyromaniac's haste is up for `targets` burning enemies: three or more. Defined in Pyromaniac.cpp.
    bool PyromaniacActive(uint32 targets);

    /// The haste Pyromaniac gives a mage who knows `talentSpell` (34293 or 34295): that spell's effect 0 value; 0 for
    /// any other spell, or when the spell store lacks it. Defined in Pyromaniac.cpp.
    int32 PyromaniacHaste(uint32 talentSpell);
}

#endif
