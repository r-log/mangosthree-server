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

#ifndef MANGOSSERVER_SPELLS_CLASSES_WARRIOR_CONCUSSIONBLOW_H
#define MANGOSSERVER_SPELLS_CLASSES_WARRIOR_CONCUSSIONBLOW_H

#include "spells/classes/warrior/Warrior.h"

/**
 * @file ConcussionBlow.h
 * @brief Concussion Blow's damage: the leaves of ConcussionBlow.cpp.
 *
 * The 4.3.4 client's text of Concussion Blow (12809) reads "Stuns the opponent for $d and deals ${$m3/100*$AP} damage
 * (based on attack power)." Its first effect is the stun (5 seconds), its second a school damage of 0 and its third a
 * dummy of 75, the percent of attack power the text names. ConcussionBlow.cpp registers one row, at the effect-value
 * hook of 12809 at the school damage effect: the value becomes the percent the third effect holds of the caster's
 * attack power, so the hit takes the caster's and the target's damage modifiers as any school damage does. The dummy
 * effect then reaches no row and ends.
 */

namespace Warrior
{
    /// Registers the effect-value row of Concussion Blow on `registry`; answers the rows registered (1).
    uint32 RegisterConcussionBlow(SpellHandlerRegistry& registry);

    /// Concussion Blow (12809).
    uint32 const CONCUSSION_BLOW = 12809;

    /// The damage of the hit: `percent` of `attackPower`, the fraction cut off; 0 for a percent or an attack power of 0
    /// or less.
    int32 ConcussionBlowValue(int32 percent, float attackPower);
}

#endif
