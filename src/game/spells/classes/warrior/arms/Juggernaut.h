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

#ifndef MANGOSSERVER_SPELLS_CLASSES_WARRIOR_JUGGERNAUT_H
#define MANGOSSERVER_SPELLS_CLASSES_WARRIOR_JUGGERNAUT_H

#include "spells/classes/warrior/Warrior.h"

/**
 * @file Juggernaut.h
 * @brief Juggernaut: the leaves of Juggernaut.cpp, and the spells Charge casts for it (Charge.cpp).
 *
 * The 4.3.4 client's text reads "Your Charge also increases the critical strike chance of your next Mortal Strike or
 * Slam by 25% for 10 sec, and Charge and Intercept share a cooldown". The talent (64976) holds the cooldown cut of
 * Charge; Charge casts two spells at himself with it: 96216, whose category (1158) is Intercept's with 15 s, and the
 * charged modifier 65156 (+25 critical strike chance on Mortal Strike and Slam, one charge, 10 s). Juggernaut.cpp
 * registers one check-proc row on 65156, which lets only Mortal Strike (12294) and Slam's hit (50782) spend the charge
 * and refuses every other event. The cast of Slam (1464) is refused because its cast end runs before the dummy effect
 * casts Slam's hit; the hit's own cast end spends the charge and the hit keeps it (the spell mods a cast end takes stay
 * with the spell for its hits). Any other cast is refused because 65156 has no proc row of its own, and the engine
 * lets a cast with no class options through its mask test: Blood Frenzy's 30070 and 46857, which Rend casts, would
 * spend the charge between Charge and Mortal Strike. The retail 4.3.4 sniff (build 15595, 2012-05-28) shows every one
 * of 83 Charges casting 96216 and putting 65156 on, and 55 of 55 early removals of 65156 with a Mortal Strike.
 *
 * The other half of the shared cooldown is Intercept's (fury/Intercept.cpp): with the talent, Intercept casts 96215,
 * whose category (1219) is Charge's, at the caster.
 */

namespace Warrior
{
    /// Registers the charged modifier's row on `registry`; answers 1, the rows registered.
    uint32 RegisterJuggernaut(SpellHandlerRegistry& registry);

    /// The talent, held by the warrior who may cast the two spells below with Charge.
    uint32 const JUGGERNAUT = 64976;
    /// The spell whose category (1158, 15 s) Intercept shares: cast by Charge at himself.
    uint32 const JUGGERNAUT_COOLDOWN = 96216;
    /// The charged modifier: +25 critical strike chance on the next Mortal Strike or Slam, cast by Charge at himself.
    uint32 const JUGGERNAUT_CHARGE = 65156;

    /// Mortal Strike, one of the two spells that spend the charge.
    uint32 const MORTAL_STRIKE = 12294;

    /// Whether an event of `spellId` may spend the charge: Mortal Strike (12294) and Slam's hit (50782). Slam's cast
    /// (1464, whose cast end comes before its hit) and every other spell may not.
    bool JuggernautSpendsChargeFrom(uint32 spellId);
}

#endif
