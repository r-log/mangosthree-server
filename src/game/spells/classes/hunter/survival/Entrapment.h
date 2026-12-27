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

#ifndef MANGOSSERVER_SPELLS_CLASSES_HUNTER_SURVIVAL_ENTRAPMENT_H
#define MANGOSSERVER_SPELLS_CLASSES_HUNTER_SURVIVAL_ENTRAPMENT_H

#include "spells/classes/hunter/Hunter.h"

/**
 * @file Entrapment.h
 * @brief Entrapment (19184, 19387): an Ice or Snake Trap that goes off roots those in the area once (19185, 64803),
 * not who walks in later. The talent's row takes the end of the trap spell's cast, whose victim is the unit that set
 * the trap off.
 */

namespace Hunter
{
    /// Registers the proc rows of both ranks on `registry`; answers 2, the rows registered.
    uint32 RegisterEntrapment(SpellHandlerRegistry& registry);
}

#endif
