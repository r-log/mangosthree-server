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

#ifndef MANGOSSERVER_SPELLS_CLASSES_WARRIOR_BLOODTHIRST_H
#define MANGOSSERVER_SPELLS_CLASSES_WARRIOR_BLOODTHIRST_H

#include "spells/classes/warrior/Warrior.h"

/**
 * @file Bloodthirst.h @brief Bloodthirst, its buff and its heal: the leaves of Bloodthirst.cpp.
 *
 * The 4.3.4 client's text of Bloodthirst (23881) reads "Instantly attack the target causing ${$AP*$m1/100} damage. In
 * addition, the next $23885n successful melee attacks will restore ${$m2/1000}.1% of the maximum health. This effect
 * lasts $23885d". Its first effect (a school damage) holds 43 and 0.529 a level (80 at level 85), the percent of attack
 * power the text names; its second (a dummy, 500) is the amount the text divides by 1000 for the percent of maximum
 * health a charge heals; Glyph of Bloody Healing (58369) raises it by 40 percent (700) as a modifier of that effect.
 * Bloodthirst.cpp registers four rows:
 *  - the effect-value row of 23881 at its first effect: the value becomes the percent of the caster's attack power;
 *  - the dummy-effect row of 23881 at its second effect: the caster casts the buff 23885 at himself with the effect's
 *    value as its first effect's amount (an aura that triggers 23880, three charges, 8000 ms);
 *  - the check-proc row of 23885: the Bloodthirst that put the buff on him never spends one of its three charges (its
 *    hit comes after the dummy effect, so the buff would take it), every other event reaches the engine's own test;
 *  - the on-proc row of 23885: the heal is the aura's amount over 100000 of his maximum health (the text's $m2/1000
 *    percent), then his damage operation of 23880 once, and 23880 is cast with it as its amount. 23880 has no
 *    SpellCategories row in the 15595 data, so its damage class is none and the healing bonus returns before its own
 *    damage step: Field Dressing's +20% (84580, an operation on the class mask of 23880) reaches the heal only here,
 *    and its operation on periodic damage (the same rank's third effect) is never applied. The healing he receives
 *    (Field Dressing's own first effect, 6%) still comes at the heal. The row returns the proc as done, so the engine
 *    drops the charge and the generic trigger does not cast 23880 again with its own base points.
 */

namespace Warrior
{
    /// Registers the four rows of Bloodthirst on `registry`; answers the rows registered.
    uint32 RegisterBloodthirst(SpellHandlerRegistry& registry);

    /// Bloodthirst, the buff it puts on the caster (three charges) and the heal each charge casts.
    uint32 const BLOODTHIRST = 23881;
    uint32 const BLOODTHIRST_BUFF = 23885;
    uint32 const BLOODTHIRST_HEAL = 23880;

    /// The divisor the text's $m2/1000 percent puts on the buff's amount, as a share of the maximum health: the amount
    /// over a thousand is a percent, so over a hundred thousand it is a fraction.
    uint32 const BLOODTHIRST_HEAL_DIVISOR = 100000;

    /// The first effect's value as the damage: `percent` of `attackPower`, the fraction cut off; 0 for a percent or an
    /// attack power of 0 or less.
    int32 BloodthirstValue(int32 percent, float attackPower);

    /// One charge's heal: `amount` over 100000 of `maxHealth`, the fraction cut off; 0 for an amount of 0 or less.
    int32 BloodthirstHeal(uint32 maxHealth, int32 amount);

    /// Whether an event of the spell `spellId` (0 for a white swing) may spend a charge of the buff: every event but
    /// the one of Bloodthirst itself.
    bool BloodthirstBuffProcsFrom(uint32 spellId);
}

#endif
