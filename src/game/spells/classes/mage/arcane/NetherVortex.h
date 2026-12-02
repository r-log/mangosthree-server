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

#ifndef MANGOSSERVER_SPELLS_CLASSES_MAGE_ARCANE_NETHERVORTEX_H
#define MANGOSSERVER_SPELLS_CLASSES_MAGE_ARCANE_NETHERVORTEX_H

#include "spells/classes/mage/Mage.h"

/**
 * @file NetherVortex.h
 * @brief The leaves NetherVortex.cpp defines for the files and tests that call them.
 */

namespace Mage
{
    /// Whether `mage` has his Slow (31589) on a unit: the single-target aura he tracks (Slow affects one target at a
    /// time). Defined in NetherVortex.cpp.
    bool HasSlowOut(Unit const& mage);

    /// Whether Nether Vortex casts Slow (31589) for an event: a hit, normal or critical (`procEx`), of Arcane Blast
    /// (30451, `procSpellId`) that dealt damage (`damage` above 0), while none of the mage's Slow is on any unit
    /// (`slowOut` false). Defined in NetherVortex.cpp.
    bool NetherVortexSlows(uint32 procSpellId, uint32 procEx, uint32 damage, bool slowOut);
}

#endif
