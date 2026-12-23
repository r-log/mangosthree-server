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

#ifndef MANGOSSERVER_SPELLS_CLASSES_WARRIOR_SHATTERINGTHROW_H
#define MANGOSSERVER_SPELLS_CLASSES_WARRIOR_SHATTERINGTHROW_H

#include "spells/classes/warrior/Warrior.h"

/**
 * @file ShatteringThrow.h
 * @brief Shattering Throw's removal of invulnerabilities: the ids of ShatteringThrow.cpp.
 *
 * The 4.3.4 client's text of Shattering Throw (64382) reads "Throws your weapon at the enemy causing damage, reducing
 * the armor on the target ... or removing any invulnerabilities". No effect of 64382 names the second half; 64380
 * does (one script effect, aimed at the enemy, unaffected by invulnerability). ShatteringThrow.cpp registers two rows:
 * the after-cast row of 64382, which takes the target's auras of the shield mechanic (29: Divine Shield 642, Ice Block
 * 45438, Hand of Protection 1022) off and casts 64380 at it, triggered, and the dummy-effect row of 64380's script
 * effect, which takes the same auras off. 64380 has the client data's speed 50, so its hit is delayed and the engine's
 * immunity recheck refuses it on a shielded target; the after-cast row therefore does the removal itself.
 */

namespace Warrior
{
    /// Registers Shattering Throw's rows on `registry`; answers 2, the rows registered.
    uint32 RegisterShatteringThrow(SpellHandlerRegistry& registry);

    /// Shattering Throw, the flying throw the warrior casts.
    uint32 const SHATTERING_THROW = 64382;

    /// Shattering Throw's removal, the spell with the script effect.
    uint32 const SHATTERING_THROW_REMOVAL = 64380;

    /// The mask of the shield mechanic (29, MECHANIC_IMMUNE_SHIELD) as UnitAuras::RemoveAurasAtMechanicImmunity reads it:
    /// bit 28.
    uint32 const IMMUNE_SHIELD_MECHANIC_MASK = 1u << (29 - 1);
}

#endif
