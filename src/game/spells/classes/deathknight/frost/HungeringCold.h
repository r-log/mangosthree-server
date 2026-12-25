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

#ifndef MANGOSSERVER_SPELLS_CLASSES_DEATHKNIGHT_HUNGERINGCOLD_H
#define MANGOSSERVER_SPELLS_CLASSES_DEATHKNIGHT_HUNGERINGCOLD_H

#include "spells/classes/deathknight/DeathKnight.h"

/**
 * @file HungeringCold.h
 * @brief Hungering Cold: the ids and leaf of HungeringCold.cpp.
 *
 * Hungering Cold (49203) freezes the enemies around the knight. HungeringCold.cpp gives each of them his Frost Fever
 * before the freeze is on, so nothing of the fever can end it, and lets no disease's damage end it, whoever's the
 * disease is; any other damage does.
 */

namespace DeathKnight
{
    /// Registers the pre-hit and the check-proc rows on `registry`; answers 2, the rows registered.
    uint32 RegisterHungeringCold(SpellHandlerRegistry& registry);

    uint32 const HUNGERING_COLD = 49203;

    /// Whether an event of a spell of dispel type `dispel` (DISPEL_NONE for a white hit) may end the freeze: every one
    /// but a disease's.
    bool HungeringColdThaws(uint32 dispel);
}

#endif
