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

#ifndef MANGOSSERVER_SPELLS_CLASSES_WARRIOR_BLOODSURGE_H
#define MANGOSSERVER_SPELLS_CLASSES_WARRIOR_BLOODSURGE_H

#include "spells/classes/warrior/Warrior.h"

/**
 * @file Bloodsurge.h
 * @brief Bloodsurge's buff: the id and the leaf of Bloodsurge.cpp.
 *
 * The 4.3.4 client's text of Bloodsurge (46913 to 46915, which trigger 46916) reads "Your Bloodthirst hits have a
 * chance of making your next Slam instant, free, and deal 20% more damage for 10 sec". The buff (46916: one charge,
 * 10000 ms) holds two modifiers of -100 percent on Slam's class mask, one on the cast time and one on the cost, and has
 * no proc row of its own, so the engine's cast-end rule for a charged modifier decides which cast spends the charge:
 * the cast of Slam (1464), whose cost and cast time the buff changed, hit or miss. Bloodsurge.cpp registers two rows.
 * The check-proc row on 46916 lets only that cast spend it and refuses every other event, the four hits Slam casts
 * included, so that no hit takes a charge the cast has already taken and a cast with no class options of its own takes
 * none. The after-cast row is the body Sudden Death's buff has (Warrior::ExtraChargeAfterCast, arms/SuddenDeath.cpp): a
 * warrior in four pieces of the Item - Warrior T10 Melee 4P Bonus (70847) casts Extra Charge! (70849) when the buff is
 * cast, with the chance of the piece's first effect.
 * Slam's dummy effect runs after that cast end, so it does not read the buff: it reads the cast time the cast
 * began with, which is 0 only when the buff made it instant (fury/Slam.cpp).
 */

namespace Warrior
{
    /// Registers the buff's two rows on `registry`, the check-proc row and the after-cast row; answers 2, the rows
    /// registered.
    uint32 RegisterBloodsurge(SpellHandlerRegistry& registry);

    /// Bloodsurge's buff: Slam instant and free, one charge, 10 seconds; the hit Slam then casts deals 20 percent more.
    uint32 const BLOODSURGE_BUFF = 46916;

    /// Whether an event of `spellId` may spend the buff's charge: Slam's cast (1464), at its cast end, whether the Slam
    /// then hits or misses. The four hits Slam casts (50782, 50783, 81101 and 97992), a swing with no spell and every
    /// other spell may not.
    bool BloodsurgeSpendsChargeFrom(uint32 spellId);
}

#endif
