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

#ifndef MANGOSSERVER_SPELLS_CLASSES_WARRIOR_HEROICSTRIKE_H
#define MANGOSSERVER_SPELLS_CLASSES_WARRIOR_HEROICSTRIKE_H

#include "spells/classes/warrior/Warrior.h"

/**
 * @file HeroicStrike.h
 * @brief Heroic Strike's damage: the leaf of HeroicStrike.cpp.
 *
 * The 4.3.4 client's text of Heroic Strike (78) reads "instantly deals ${8+$ap*60/100} physical damage": 8 and 60
 * percent of attack power. Spell.dbc holds neither number as a readable share (the first effect's 4 answers 5, and the
 * 60 of the second effect scales half a point a level), so the two are typed here from the text. HeroicStrike.cpp
 * registers one row, the effect-value row of 78 at its first effect; the caster's done bonuses, the crit and the armor
 * follow as for any melee hit.
 */

namespace Warrior
{
    /// Registers Heroic Strike's row on `registry`; answers 1, the rows registered.
    uint32 RegisterHeroicStrike(SpellHandlerRegistry& registry);

    /// Heroic Strike.
    uint32 const HEROIC_STRIKE = 78;

    /// The first effect's value at `attackPower`: 8 plus 60 percent of it, the fraction cut off.
    int32 HeroicStrikeValue(float attackPower);
}

#endif
