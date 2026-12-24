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

#ifndef MANGOSSERVER_SPELLS_CLASSES_DEATHKNIGHT_RUNICEMPOWERMENT_H
#define MANGOSSERVER_SPELLS_CLASSES_DEATHKNIGHT_RUNICEMPOWERMENT_H

#include "spells/classes/deathknight/DeathKnight.h"

/**
 * @file RunicEmpowerment.h
 * @brief Runic Empowerment (81229): the rows of RunicEmpowerment.cpp.
 *
 * A landed Death Coil, Frost Strike or Rune Strike has a 45 percent chance (the client's) to ready a rune that waits
 * behind its pair. The world's spell_proc_event row holds the three spells and the landed hit; an off-hand strike is no
 * second roll. A death knight with Runic Corruption gets that talent's haste instead.
 */

namespace DeathKnight
{
    /// Registers the check-proc and on-proc rows; answers 2, the rows registered.
    uint32 RegisterRunicEmpowerment(SpellHandlerRegistry& registry);

    uint32 const RUNIC_EMPOWERMENT = 81229;
}

#endif
