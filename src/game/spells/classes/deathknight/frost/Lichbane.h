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

#ifndef MANGOSSERVER_SPELLS_CLASSES_DEATHKNIGHT_LICHBANE_H
#define MANGOSSERVER_SPELLS_CLASSES_DEATHKNIGHT_LICHBANE_H

#include "spells/classes/deathknight/DeathKnight.h"

/**
 * @file Lichbane.h
 * @brief Rune of Lichbane: the leaf of Lichbane.cpp.
 *
 * The rune's hit 56903 deals a part of the weapon's damage as Fire and, by its text, "Causes double damage to Undead".
 * The client gives it that part alone, so Lichbane.cpp doubles the hit on a unit of the undead creature type: a
 * creature, or a player who is undead for the time (a death knight in Lichborne).
 */

namespace DeathKnight
{
    /// Registers the hit row of 56903 on `registry`; answers 1, the rows registered.
    uint32 RegisterLichbane(SpellHandlerRegistry& registry);

    /// Whether a unit of `creatureTypeMask` (Unit::GetCreatureTypeMask) takes the hit twice: it is undead.
    bool LichbaneDoubles(uint32 creatureTypeMask);
}

#endif
