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

#ifndef MANGOSSERVER_SPELLS_CLASSES_WARRIOR_GAGORDER_H
#define MANGOSSERVER_SPELLS_CLASSES_WARRIOR_GAGORDER_H

#include "spells/classes/warrior/Warrior.h"

/**
 * @file GagOrder.h
 * @brief Gag Order's silence: the leaves of GagOrder.cpp.
 *
 * The 4.3.4 client's text of Gag Order (12311, 12958) reads "Gives your Pummel and Heroic Throw a $h% chance to
 * silence the target for $18498d. Also lowers the cooldown on Heroic Throw by $/1000;s2 sec." Its first effect is a
 * dummy aura that names the silence (18498, 3 seconds) as its trigger spell and cannot cast it by itself; its second
 * is the cooldown cut (a modifier the engine applies). The proc chance is the aura's own (50 and 100 percent). The
 * world database's proc row names the two spells. GagOrder.cpp registers one row on each rank, at the on-proc hook of
 * the first effect: the warrior casts the silence at the unit his Pummel or Heroic Throw struck, triggered, and the
 * proc is done. An event with no spell (a swing) and an event with no victim cast nothing.
 */

namespace Warrior
{
    /// Registers the on-proc rows of Gag Order's two ranks on `registry`; answers the rows registered (2).
    uint32 RegisterGagOrder(SpellHandlerRegistry& registry);

    /// Gag Order, ranks 1 and 2, and the silence both cast.
    uint32 const GAG_ORDER_RANK_1 = 12311;
    uint32 const GAG_ORDER_RANK_2 = 12958;
    uint32 const GAG_ORDER_SILENCE = 18498;
}

#endif
