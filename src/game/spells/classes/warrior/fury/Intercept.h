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

#ifndef MANGOSSERVER_SPELLS_CLASSES_WARRIOR_INTERCEPT_H
#define MANGOSSERVER_SPELLS_CLASSES_WARRIOR_INTERCEPT_H

#include "spells/classes/warrior/Warrior.h"

/**
 * @file Intercept.h
 * @brief What Intercept casts for Juggernaut: the leaf of Intercept.cpp.
 *
 * The 4.3.4 client's text of Juggernaut (64976) ends "Charge and Intercept now share a cooldown". Charge casts the one
 * half (96216, whose category 1158 is Intercept's, 15 s: Juggernaut.h). The other half is 96215, its mirror: category
 * 1219 (Charge's), 30 s (Intercept's own cooldown), and Charge's spell class mask, so Juggernaut's cooldown cut (-2 s
 * on that mask) reaches it: 28 s. Nothing in the client's data casts it, and Intercept's own category (1158) is not
 * Charge's. Intercept.cpp registers one after-cast row on Intercept (20252): a caster who holds Juggernaut casts 96215
 * at himself, triggered. The retail sniff holds no Intercept, so the row follows the data and the talent's text.
 */

namespace Warrior
{
    /// Registers Intercept's row on `registry`; answers 1, the rows registered.
    uint32 RegisterIntercept(SpellHandlerRegistry& registry);

    /// Intercept (Berserker Stance).
    uint32 const INTERCEPT = 20252;
    /// The spell whose category (1219, 30 s) Charge shares: cast by Intercept at the caster, with Juggernaut.
    uint32 const INTERCEPT_CHARGE_COOLDOWN = 96215;
}

#endif
