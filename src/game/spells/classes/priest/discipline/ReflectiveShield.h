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

#ifndef MANGOSSERVER_SPELLS_CLASSES_PRIEST_REFLECTIVESHIELD_H
#define MANGOSSERVER_SPELLS_CLASSES_PRIEST_REFLECTIVESHIELD_H

#include "spells/classes/priest/Priest.h"

/**
 * @file ReflectiveShield.h
 * @brief Reflective Shield (33201, 33202), the Discipline talent that reflects a part of what a priest's own shield
 * absorbs back at the attacker: the rows of ReflectiveShield.cpp.
 *
 * ReflectiveShield.cpp registers one row at the absorb hook, on the nine shields the talent reflects from: the
 * priest's Power Word: Shield (17) and the item and effect shields of the priest's family that carry its mask (27607,
 * 27779, 44175, 44291, 46193, 71548, 71780, 71781). The row records the reflect (33619) and never takes the shield's
 * part of the blow itself, so the generic step spends the shield as any other.
 */

namespace Priest
{
    /// Registers Reflective Shield's absorb row on the nine shields on `registry`; answers 9, the rows registered.
    uint32 RegisterReflectiveShield(SpellHandlerRegistry& registry);
}

#endif
