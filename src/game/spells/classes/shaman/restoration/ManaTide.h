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

#ifndef MANGOSSERVER_SPELLS_CLASSES_SHAMAN_RESTORATION_MANATIDE_H
#define MANGOSSERVER_SPELLS_CLASSES_SHAMAN_RESTORATION_MANATIDE_H

#include "spells/classes/shaman/Shaman.h"

/**
 * @file ManaTide.h
 * @brief Mana Tide Totem (16190): the health of the totem it summons: the leaves of ManaTide.cpp.
 *
 * ManaTide.cpp registers an effect-value row on 16190 effect 0, the summon. The client's text of the spell reads "a Mana
 * Tide Totem with $16190s2% of the caster's health": effect 1's value, 10, is that percent, and the summon's own value (5)
 * is not read by the totem's health. The totem's body, Mana Tide (16191), is the Restoration wave's.
 */

namespace Shaman
{
    /// Registers Mana Tide Totem's effect-value row on `registry`; answers 1, the rows registered.
    uint32 RegisterManaTide(SpellHandlerRegistry& registry);

    /// The health of a Mana Tide Totem summoned by a shaman of `maxHealth` maximum health: `percent` (16190 effect 1's
    /// value) of it, rounded down; 0 for a percent of 0 or less.
    uint32 ManaTideHealth(uint32 maxHealth, int32 percent);
}

#endif
