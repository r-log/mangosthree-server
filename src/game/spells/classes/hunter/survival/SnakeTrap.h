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

#ifndef MANGOSSERVER_SPELLS_CLASSES_HUNTER_SURVIVAL_SNAKETRAP_H
#define MANGOSSERVER_SPELLS_CLASSES_HUNTER_SURVIVAL_SNAKETRAP_H

#include "spells/classes/hunter/Hunter.h"

/**
 * @file SnakeTrap.h
 * @brief The snakes of Snake Trap (57879: four Venomous Snakes 19833 and four Vipers 19921 for 15 s): the leaves of
 * SnakeTrap.cpp.
 *
 * As retail 4.3.4 shows them, each holds Deadly Poison (34657, a strike may poison: 34655) and the hunter's pet
 * scaling passives 61017 and 89446, and the Venomous Snake now and then casts Crippling Poison (25809) or
 * Mind-numbing Poison (25810). With the Glyph of Snake Trap (56849) they hold the pets' avoidance (65220), 90% less
 * from area spells.
 * A snake is its hunter's guardian, by the trap too (the trigger of 57879 is cast by him): it fights what he fights,
 * else what comes near it.
 */

namespace Hunter
{
    /// Registers the snakes' AI (once) and the row of the trigger of 57879 on `registry`; answers 1.
    uint32 RegisterSnakeTrap(SpellHandlerRegistry& registry);
}

#endif
