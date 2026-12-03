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

#ifndef MANGOSSERVER_SPELLS_CLASSES_PRIEST_VAMPIRICTOUCH_H
#define MANGOSSERVER_SPELLS_CLASSES_PRIEST_VAMPIRICTOUCH_H

#include "spells/classes/priest/Priest.h"

/**
 * @file VampiricTouch.h
 * @brief Vampiric Touch (34914), the Shadow damage over time: the mana its hits give back: the row of
 * VampiricTouch.cpp.
 *
 * VampiricTouch.cpp registers one proc row on the aura's dummy effects: a hit of the priest's target who is the
 * aura's caster has the caster cast Replenishment (57669) at himself, once for each hit. SinAndPunishment.cpp holds
 * Vampiric Touch's remove row.
 */

namespace Priest
{
    /// Registers Vampiric Touch's on-proc row on `registry`; answers 1, the rows registered.
    uint32 RegisterVampiricTouch(SpellHandlerRegistry& registry);
}

#endif
