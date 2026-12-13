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

#ifndef MANGOSSERVER_SPELLS_CLASSES_WARRIOR_SHIELDWALL_H
#define MANGOSSERVER_SPELLS_CLASSES_WARRIOR_SHIELDWALL_H

#include "spells/classes/warrior/arms/Retaliation.h"

/**
 * @file ShieldWall.h
 * @brief Shield Wall's Disciplines Excluded: the id of ShieldWall.cpp.
 *
 * ShieldWall.cpp registers one row, the after-cast row of Shield Wall (871): Disciplines Excluded (98836, in
 * Retaliation.h) on the warrior. The 4.3.4 client data excludes 98836 on exactly Retaliation, Recklessness and Shield
 * Wall; the retail sniff holds no Shield Wall to show it, and the data decides.
 */

namespace Warrior
{
    /// Registers Shield Wall's row on `registry`; answers 1, the rows registered.
    uint32 RegisterShieldWall(SpellHandlerRegistry& registry);

    /// Shield Wall.
    uint32 const SHIELD_WALL = 871;
}

#endif
