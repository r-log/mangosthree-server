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

#ifndef MANGOSSERVER_SPELLS_CLASSES_WARRIOR_DEVASTATE_H
#define MANGOSSERVER_SPELLS_CLASSES_WARRIOR_DEVASTATE_H

#include "spells/classes/warrior/Warrior.h"

/**
 * @file Devastate.h
 * @brief Devastate's damage for each Sunder Armor and the Sunder Armor it applies: the leaves of Devastate.cpp.
 *
 * The 4.3.4 client's text of Devastate (20243) reads "Sunder the target's armor causing the Sunder Armor effect. In
 * addition, causes $m1% of weapon damage plus $s2 for each application of Sunder Armor on the target. The Sunder Armor
 * effect can stack up to $u times." Its first effect is the weapon percent (150 at level 85) and its second the
 * normalized weapon damage, which holds the 854 the text names. Devastate.cpp registers three rows. The pre-hit row of
 * 20243 runs for a hit that lands (never for a dodged, parried or missed one), before the hit's effects and its armor
 * step: the caster casts the debuff at the target, one more stack, a refresh at the limit, so the Sunder Armor comes
 * first, as the text reads, and its armor cut applies to the hit. The effect-value row of 20243 at the second effect then
 * multiplies the 854 by the stacks of the caster's Sunder Armor (58567) on the target, that new one included, up to the
 * debuff's stack limit (a clean target takes 854, one stack 1708, two or three 2562); a Sunder Armor that did not land
 * (an immune target) still counts as one application. The after-hit row of 20243 casts the debuff with Glyph of Sunder
 * Armor (58387) at the nearest other enemy within SUNDER_ARMOR_REACH of the target too. Spell::EffectWeaponDmg reads each
 * weapon effect's value through its effect-value row.
 */

namespace Warrior
{
    /// Registers Devastate's pre-hit, effect-value and after-hit rows on `registry`; answers the rows registered (3).
    uint32 RegisterDevastate(SpellHandlerRegistry& registry);

    /// Devastate.
    uint32 const DEVASTATE = 20243;

    /// The second effect's value `value`, taken once for each Sunder Armor the target holds after the hit's own: `value`
    /// times the smaller of `stacks` and `limit`, no stack counting as one and a limit of 0 as 1.
    int32 DevastateValue(int32 value, uint32 stacks, uint32 limit);
}

#endif
