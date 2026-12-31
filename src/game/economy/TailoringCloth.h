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

#ifndef MANGOS_TAILORING_CLOTH_H
#define MANGOS_TAILORING_CLOTH_H

#include "Platform/Define.h"

/**
 * @file TailoringCloth.h
 * @brief A tailor's extra cloth from a corpse.
 *
 * A Blizzard hotfix of the first weeks of Cataclysm set it: from a corpse that holds cloth, a tailor of 400 or more
 * has a 50% chance to get the same cloth once more, as loot only he sees.
 */

namespace TailoringCloth
{
    constexpr uint32 SKILL = 400;                           ///< Tailoring needed
    constexpr uint32 CHANCE = 50;                           ///< percent, once per tailor and corpse

    /// Whether a tailor of `skill` gets the extra for a corpse with `stacks` stacks of cloth; `roll` is 0 to 99.
    constexpr bool Extra(uint32 skill, uint32 roll, uint32 stacks)
    {
        return stacks && skill >= SKILL && roll < CHANCE;
    }
}

#endif
