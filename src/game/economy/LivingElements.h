/*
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

#ifndef MANGOS_LIVING_ELEMENTS_H
#define MANGOS_LIVING_ELEMENTS_H

#include "Platform/Define.h"

/**
 * @file LivingElements.h
 * @brief Transmute: Living Elements: which volatile it gives where.
 *
 * In Mount Hyjal, Deepholm, Uldum and Vashj'ir the transmute gives that place's element; anywhere else a random one.
 * A Transmutation Master's extra is a small random helping besides, wherever he stands.
 */

namespace LivingElements
{
    constexpr uint32 SPELL = 78866;                         ///< Transmute: Living Elements
    constexpr uint32 VOLATILE_FIRE = 52325;
    constexpr uint32 VOLATILE_WATER = 52326;
    constexpr uint32 VOLATILE_EARTH = 52327;
    constexpr uint32 VOLATILE_AIR = 52328;

    /// The element the zone gives, or 0 where the element is random.
    constexpr uint32 ElementOfZone(uint32 zoneId)
    {
        switch (zoneId)
        {
            case 616:                                       // Mount Hyjal
                return VOLATILE_FIRE;
            case 4815:                                      // Kelp'thar Forest
            case 5144:                                      // Shimmering Expanse
            case 5145:                                      // Abyssal Depths
            case 5146:                                      // Vashj'ir
                return VOLATILE_WATER;
            case 5042:                                      // Deepholm
                return VOLATILE_EARTH;
            case 5034:                                      // Uldum
                return VOLATILE_AIR;
            default:
                return 0;
        }
    }
}

#endif
