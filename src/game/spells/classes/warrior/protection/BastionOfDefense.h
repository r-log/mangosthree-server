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

#ifndef MANGOSSERVER_SPELLS_CLASSES_WARRIOR_BASTIONOFDEFENSE_H
#define MANGOSSERVER_SPELLS_CLASSES_WARRIOR_BASTIONOFDEFENSE_H

#include "spells/classes/warrior/Warrior.h"

/**
 * @file BastionOfDefense.h
 * @brief Bastion of Defense's enrage under Enraged Regeneration: the leaves of BastionOfDefense.cpp.
 *
 * The 4.3.4 client's text of Bastion of Defense (29593, 29594) reads "Reduces the chance you'll be critically hit by
 * melee attacks by $s1% while in Defensive Stance. In addition, when you block, dodge or parry an attack you have a
 * $h% chance to become Enraged, increasing physical damage done by $57514s1% for $57514d." Its second effect triggers
 * the buff (57514, 57516: a dispel type 9, Enrage, aura), and the text of Enraged Regeneration (55694) forbids new
 * Enrage effects while it stands, as the Fury talents' rows do (Warrior::NewEnrageBlocked). BastionOfDefense.cpp
 * registers one row on each rank, at the check-proc hook: the event is refused while the warrior holds Enraged
 * Regeneration, and every other event goes on to the engine's own tests (the row's hit kinds, the chance).
 */

namespace Warrior
{
    /// Registers the check-proc rows of Bastion of Defense's two ranks on `registry`; answers the rows registered (2).
    uint32 RegisterBastionOfDefense(SpellHandlerRegistry& registry);

    /// Bastion of Defense, ranks 1 and 2, and the enrage each triggers.
    uint32 const BASTION_OF_DEFENSE_RANK_1 = 29593;
    uint32 const BASTION_OF_DEFENSE_RANK_2 = 29594;
    uint32 const BASTION_ENRAGE_RANK_1 = 57514;
    uint32 const BASTION_ENRAGE_RANK_2 = 57516;
}

#endif
