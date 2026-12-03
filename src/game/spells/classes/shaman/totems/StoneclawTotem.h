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

#ifndef MANGOSSERVER_SPELLS_CLASSES_SHAMAN_TOTEMS_STONECLAWTOTEM_H
#define MANGOSSERVER_SPELLS_CLASSES_SHAMAN_TOTEMS_STONECLAWTOTEM_H

#include "spells/classes/shaman/Shaman.h"

#include <vector>

/**
 * @file StoneclawTotem.h
 * @brief Stoneclaw Totem's shield (55328, the totem's second spell): which totems it shields and what it puts on the
 * shaman under Glyph of Stoneclaw Totem: the leaves of StoneclawTotem.cpp.
 *
 * StoneclawTotem.cpp registers a dummy-effect row on 55328 effect 0, a script effect at the totem's master. The totem
 * casts the absorb 55277 at each of its owner's other totems, for the effect's value (the client's text $55328s1:
 * 9.353 times the level's scaling, 4143 at level 85); a shaman who holds Glyph of Stoneclaw Totem (63298) gets the same
 * absorb himself, for the glyph's effect 0 (4) times that value (the text's ${$55328m1*4}).
 */

namespace Shaman
{
    /// Registers Stoneclaw Totem's dummy-effect row on `registry`; answers 1, the rows registered.
    uint32 RegisterStoneclawTotem(SpellHandlerRegistry& registry);

    /// The totem slots (TotemSlot values: 0 fire, 1 earth, 2 water, 3 air) whose totems the Stoneclaw Totem standing in
    /// `ownSlot` shields: every slot but its own, in slot order. A slot out of range (a totem that stands in none)
    /// leaves all four.
    std::vector<uint32> StoneclawShieldedSlots(uint32 ownSlot);

    /// The absorb a shaman under Glyph of Stoneclaw Totem gets: the shield of the totems `shield` times the glyph's
    /// amount `times`, held to what an int32 holds; 0 for no shield or no times.
    int32 StoneclawGlyphShield(int32 shield, int32 times);
}

#endif
