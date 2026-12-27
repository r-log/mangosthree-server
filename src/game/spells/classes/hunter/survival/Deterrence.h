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

#ifndef MANGOSSERVER_SPELLS_CLASSES_HUNTER_DETERRENCE_H
#define MANGOSSERVER_SPELLS_CLASSES_HUNTER_DETERRENCE_H

#include "spells/classes/hunter/Hunter.h"

/**
 * @file Deterrence.h
 * @brief Deterrence: the ids and leaves of Deterrence.cpp.
 *
 * Deterrence (19263) keeps the hunter from attacking and comes with two more auras on him: 67801 (ranged attacks miss,
 * spells are reflected) and 114406 (30% less damage taken). Deterrence.cpp casts both when 19263 goes off and takes
 * them off when it ends.
 */

namespace Hunter
{
    /// Registers Deterrence's rows on `registry`; answers 2, the rows registered.
    uint32 RegisterDeterrence(SpellHandlerRegistry& registry);

    uint32 const DETERRENCE = 19263;
    uint32 const DETERRENCE_REFLECT = 67801;
    uint32 const DETERRENCE_DAMAGE_REDUCTION = 114406;
}

#endif
