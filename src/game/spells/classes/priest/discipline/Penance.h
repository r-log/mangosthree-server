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

#ifndef MANGOSSERVER_SPELLS_CLASSES_PRIEST_PENANCE_H
#define MANGOSSERVER_SPELLS_CLASSES_PRIEST_PENANCE_H

#include "spells/classes/priest/Priest.h"

/**
 * @file Penance.h
 * @brief Penance (47540): the spell that casts its heal at a friend or its hurt at an enemy in its place: the row of
 * Penance.cpp.
 *
 * Penance.cpp registers one dummy-effect row on 47540. With no target the effect ends. The spell's bolts come from the
 * table FindPenanceSpells holds (a heal and a hurt for the spell); an id the table lacks logs an error and ends the
 * effect. Otherwise the cast ends as a successful one, so that no interrupt message follows it, and the priest casts
 * the heal at a unit he is friendly to, the hurt at any other, not triggered: the cast is the one the target's death
 * and the priest's own interrupts end.
 */

namespace Priest
{
    /// Registers Penance's dummy-effect row on `registry`; answers 1, the rows registered.
    uint32 RegisterPenance(SpellHandlerRegistry& registry);
}

#endif
