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

#ifndef MANGOSSERVER_SPELLS_CLASSES_SHARED_INDOMITABLE_H
#define MANGOSSERVER_SPELLS_CLASSES_SHARED_INDOMITABLE_H

#include "spells/classes/shared/Shared.h"
#include "Platform/Define.h"

/**
 * @file Indomitable.h
 * @brief The trinket Indomitable Pride (77211, 77983, 78003): a shield when an attack takes its wearer below half
 * health.
 *
 * Its equip spells (108007, 109785, 109786) are three dummy effects the client gives no trigger spell: the health line
 * (50 percent), the share of the attack's damage the shield takes (50, 43 and 56 percent) and the seconds between two
 * shields (60). The shield is 108008, physical damage only, 6 s. The gate is 108008's cooldown.
 */
namespace Shared
{
    /// The points of the shield for an attack that left `damage` for the health: `percent` of it.
    int32 IndomitableShield(uint32 damage, int32 percent);

    /// Registers the trinkets' damage-taken rows. Returns the rows registered.
    uint32 RegisterIndomitable(SpellHandlerRegistry& registry);
}

#endif
