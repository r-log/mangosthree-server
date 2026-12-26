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

#ifndef MANGOSSERVER_SPELLS_CLASSES_DRUID_RESTORATION_EMPOWEREDTOUCH_H
#define MANGOSSERVER_SPELLS_CLASSES_DRUID_RESTORATION_EMPOWEREDTOUCH_H

#include "spells/classes/druid/Druid.h"

/**
 * @file EmpoweredTouch.h
 * @brief Empowered Touch (33879, 33880): Healing Touch, Nourish and Regrowth renew the druid's Lifebloom.
 */

namespace Druid
{
    /// The after-hit rows of the three heals (5185, 8936, 50464) and the dummy-effect row of 88433; answers 4.
    uint32 RegisterEmpoweredTouch(SpellHandlerRegistry& registry);
}

#endif
