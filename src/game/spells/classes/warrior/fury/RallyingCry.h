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

#ifndef MANGOSSERVER_SPELLS_CLASSES_WARRIOR_RALLYINGCRY_H
#define MANGOSSERVER_SPELLS_CLASSES_WARRIOR_RALLYINGCRY_H

#include "spells/classes/warrior/Warrior.h"

/**
 * @file RallyingCry.h
 * @brief Rallying Cry's health: the ids and the leaf of RallyingCry.cpp.
 *
 * RallyingCry.cpp registers two rows. The first, the dummy-effect row of Rallying Cry (97462), whose first effect reaches the
 * party or raid within 30 yards: for each member the warrior casts the buff (97463, a maximum health aura of 10 s)
 * with a first effect of the member's own maximum health times the effect's value (20) over 100, the 4.3.4 client's
 * text "20% of maximum health", as the retail 4.3.4 sniff (build 15595, 2012-05-28) casts it at each member of the
 * group (packet 61626). A second row, at the buff's apply, raises the member's current health by the same amount, as
 * the sniff reads it (a pet 114510 / 114510 -> 137412 / 137412); the end keeps the engine's default.
 */

namespace Warrior
{
    /// Registers Rallying Cry's row on `registry`; answers 1, the rows registered.
    uint32 RegisterRallyingCry(SpellHandlerRegistry& registry);

    /// The health a member gains: `percent` of his `maxHealth`, truncated; 0 for a value of 0 or below.
    int32 RallyingCryHealth(uint32 maxHealth, int32 percent);

    /// Rallying Cry (the cast with the area effect).
    uint32 const RALLYING_CRY = 97462;
    /// Rallying Cry's buff (the maximum health aura).
    uint32 const RALLYING_CRY_BUFF = 97463;
}

#endif
