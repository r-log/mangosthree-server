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

#ifndef MANGOSSERVER_SPELLS_CLASSES_WARRIOR_INTIMIDATINGSHOUT_H
#define MANGOSSERVER_SPELLS_CLASSES_WARRIOR_INTIMIDATINGSHOUT_H

#include "spells/classes/warrior/Warrior.h"

#include <list>

class Unit;

/**
 * @file IntimidatingShout.h
 * @brief Intimidating Shout's targets and its glyph: the ids and the leaves of IntimidatingShout.cpp.
 *
 * Intimidating Shout (5246) has three effects: the first triggers the cower (20511, a stun of 8 s) on the cast's
 * unit target, the second (fear) and the third (movement speed) reach the enemies within 8 yards of the warrior, up
 * to five. The 4.3.4 text is "Causes the targeted enemy to cower in fear, and up to 5 additional enemies within 8
 * yards to flee": the main target only cowers, and the area effects reach the others. With the Glyph of Intimidating
 * Shout (63327) the text is "Causes the targeted enemy, and up to 5 additional enemies within 8 yards, to cower in
 * fear": every target cowers and none flees.
 *
 * IntimidatingShout.cpp registers two rows on 5246. The target row, on the second effect (the third shares its list),
 * takes the cast's unit target out of the list before the engine cuts it to five. The pre-hit row, with the glyph held,
 * takes the second and third effects off every other unit and casts the cower at it, triggered.
 */

namespace Warrior
{
    /// Registers Intimidating Shout's two rows on `registry`; answers 2, the rows registered.
    uint32 RegisterIntimidatingShout(SpellHandlerRegistry& registry);

    /// Takes `castTarget`, when given, out of `targets`: the unit the first effect already cowers is not feared too.
    void IntimidatingShoutDropCastTarget(std::list<Unit*>& targets, Unit const* castTarget);

    /// Whether a unit of the shout's area cowers in place of fleeing: the warrior holds the glyph and the unit is not
    /// the cast's unit target (which cowers by the first effect, glyph or not).
    bool IntimidatingShoutCowersInstead(bool glyph, bool isCastTarget);

    /// Intimidating Shout.
    uint32 const INTIMIDATING_SHOUT = 5246;
    /// Its cower: the stun the first effect triggers.
    uint32 const INTIMIDATING_SHOUT_COWER = 20511;
    /// Glyph of Intimidating Shout.
    uint32 const GLYPH_OF_INTIMIDATING_SHOUT = 63327;
}

#endif
