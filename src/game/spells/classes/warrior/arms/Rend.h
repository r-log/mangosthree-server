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

#ifndef MANGOSSERVER_SPELLS_CLASSES_WARRIOR_REND_H
#define MANGOSSERVER_SPELLS_CLASSES_WARRIOR_REND_H

#include "spells/classes/warrior/Warrior.h"

/**
 * @file Rend.h
 * @brief Rend's bleed: the leaf of Rend.cpp.
 *
 * The 4.3.4 client's text of Rend's bleed (94009) reads "an additional
 * ${0.25*6*(($MWB+$mwb)/2+$AP/14*$MWS)} (based on weapon damage) over $d": a quarter of the weapon
 * term on each of its six ticks, the first at the application. Spell.dbc holds the 0.25 and the 14
 * only in that text, so both are typed here. Rend.cpp registers two rows, the aura-amount row of 94009
 * at its first effect; the caster's done bonuses and the crit follow as for any periodic damage. It
 * also holds the bleed's removal row, which ends Blood Frenzy's debuff with the warrior's last bleed
 * (BloodFrenzy.h).
 */

namespace Warrior
{
    /// Registers Rend's rows on `registry`; answers 2, the rows registered (the aura amount and the removal of 94009).
    uint32 RegisterRend(SpellHandlerRegistry& registry);

    /// The bleed Rend's trigger puts on the target.
    uint32 const REND_BLEED = 94009;

    /// What the weapon term adds to one tick's amount: a quarter of the main hand's mean damage (`minDamage`,
    /// `maxDamage`) plus its attack power share (`attackPower` / 14 a second of `weaponSpeedMs`), the fraction cut off.
    int32 RendTickBonus(float minDamage, float maxDamage, float attackPower, uint32 weaponSpeedMs);
}

#endif
