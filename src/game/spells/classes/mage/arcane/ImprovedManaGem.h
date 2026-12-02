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

#ifndef MANGOSSERVER_SPELLS_CLASSES_MAGE_ARCANE_IMPROVEDMANAGEM_H
#define MANGOSSERVER_SPELLS_CLASSES_MAGE_ARCANE_IMPROVEDMANAGEM_H

#include "spells/classes/mage/Mage.h"

/**
 * @file ImprovedManaGem.h
 * @brief The leaves ImprovedManaGem.cpp defines for the files and tests that call them.
 */

namespace Mage
{
    /// The amount of each of Improved Mana Gem's two effects for one use of the Mana Gem: `percent` percent of
    /// `maxMana`, truncated; 0 for a percent of 0 or less. Defined in ImprovedManaGem.cpp.
    int32 ImprovedManaGemAmount(uint32 maxMana, int32 percent);

    /// Whether `itemEntry` is a mage's Mana Gem, the only item whose Replenish Mana (5405) gives Improved Mana Gem's
    /// buff: the Mana Gem (36799) and the older conjured gems that share its cooldown category (Mana Agate 5514, Mana
    /// Jade 5513, Mana Citrine 8007, Mana Ruby 8008, Mana Emerald 22044, Mana Sapphire 33312); never Energy Cloak
    /// (9397), the other item that casts 5405, and never 0, a cast from no item. Defined in ImprovedManaGem.cpp.
    bool IsManaGem(uint32 itemEntry);
}

#endif
