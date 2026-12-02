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

#ifndef MANGOSSERVER_SPELLS_CLASSES_MAGE_FIRE_BLASTWAVE_H
#define MANGOSSERVER_SPELLS_CLASSES_MAGE_FIRE_BLASTWAVE_H

#include "spells/classes/mage/Mage.h"

/**
 * @file BlastWave.h
 * @brief The leaves BlastWave.cpp defines for the files and tests that call them.
 */

namespace Mage
{
    /// The chance, in percent, that a Blast Wave of a mage who knows `talentSpell` (Improved Flamestrike, 84673 or
    /// 84674) calls the free Flamestrike: that spell's effect 0 value; 0 for any other spell, or when the spell store
    /// lacks it. Defined in BlastWave.cpp.
    int32 ImprovedFlamestrikeChance(uint32 talentSpell);
}

#endif
