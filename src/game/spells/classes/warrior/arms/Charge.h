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

#ifndef MANGOSSERVER_SPELLS_CLASSES_WARRIOR_CHARGE_H
#define MANGOSSERVER_SPELLS_CLASSES_WARRIOR_CHARGE_H

#include "spells/classes/warrior/Warrior.h"

/**
 * @file Charge.h
 * @brief What Charge casts when it lands: the leaf of Charge.cpp.
 *
 * Charge.cpp registers one row, at the dummy-effect hook of Charge (100). The spell's second effect is a dummy effect
 * at the caster; the row has the caster cast Charge Rage Bonus (109128: the rage and the six seconds in which it does
 * not decay) on himself and Charge Stun (7922: 1.5 seconds) on the cast's unit target, both triggered, and ends the
 * effect. The retail 4.3.4 sniff (build 15595, 2012-05-28) shows both in the same packet burst as the Charge cast
 * (packets 48621 to 48631), on every one of 83 Charges. The rage bonus is cast with the dummy effect's value as its
 * base points, so Blitz (80976, 80977: the second effect's value +50 / +100) makes the 150 of the data 200 or 250. The
 * spell's speed is the spell tables' (Spells::ChargeSpeed), not this file's. With Juggernaut (64976) the row also casts
 * 96216 and 65156 at the caster (Juggernaut.h).
 */

namespace Warrior
{
    /// Registers the Charge row on `registry`; answers 1, the rows registered.
    uint32 RegisterCharge(SpellHandlerRegistry& registry);

    /// Charge Rage Bonus, cast by the caster at himself.
    uint32 const CHARGE_RAGE_BONUS = 109128;
    /// Charge Stun, cast by the caster at the cast's unit target.
    uint32 const CHARGE_STUN = 7922;
}

#endif
