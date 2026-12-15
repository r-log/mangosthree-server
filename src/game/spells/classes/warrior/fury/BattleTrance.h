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

#ifndef MANGOSSERVER_SPELLS_CLASSES_WARRIOR_BATTLETRANCE_H
#define MANGOSSERVER_SPELLS_CLASSES_WARRIOR_BATTLETRANCE_H

#include "spells/classes/warrior/Warrior.h"

/**
 * @file BattleTrance.h
 * @brief Battle Trance's free special attack: the id and the leaf of BattleTrance.cpp.
 *
 * The 4.3.4 client's text of Battle Trance (85742 and its ranks, which trigger 12964) reads "Your Bloodthirst, Mortal
 * Strike and Shield Slam hits have a chance to make your next special attack that costs more than 5 Rage consume no
 * Rage". The buff (12964: one charge, 15000 ms) holds a -100 percent modifier on the cost of the abilities of its class
 * mask, which holds Slam's bit (0x200000), so the engine's cast-end rule spends the charge at the first cast end of
 * Slam that reaches it: Slam's own cast (1464), or, when that is refused, the cast of the hit it casts (50782, 50783,
 * 81101 or 97992, which cost nothing). BattleTrance.cpp registers one check-proc row on 12964 that refuses the hits: a
 * hit of Slam never spends the charge, and neither does Slam's cast while Bloodsurge's buff (46916) is on him, since
 * Bloodsurge made that Slam free and the charge was not needed for it. Every other event is left to the engine, so a
 * Slam that is paid for spends the charge at its own cast end, as it did.
 */

namespace Warrior
{
    /// Registers the buff's row on `registry`; answers 1, the rows registered.
    uint32 RegisterBattleTrance(SpellHandlerRegistry& registry);

    /// Battle Trance's buff: the next special attack of its mask costs no rage, one charge, 15 seconds.
    uint32 const BATTLE_TRANCE_BUFF = 12964;

    /// Whether an event of `spellId` may spend the charge, by the row's own rule: Slam's four hits (50782, 50783,
    /// 81101, 97992) and Slam's cast (1464) when Bloodsurge made it free (`freeByBloodsurge`) may not; every other
    /// event, Slam's cast that was paid for included, is left to the engine's own test, which this answers true for.
    bool BattleTranceSpendsFrom(uint32 spellId, bool freeByBloodsurge);
}

#endif
