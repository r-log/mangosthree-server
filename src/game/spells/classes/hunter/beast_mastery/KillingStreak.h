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

#ifndef MANGOSSERVER_SPELLS_CLASSES_HUNTER_BEAST_MASTERY_KILLINGSTREAK_H
#define MANGOSSERVER_SPELLS_CLASSES_HUNTER_BEAST_MASTERY_KILLINGSTREAK_H


#include "Platform/Define.h"

class SpellHandlerRegistry;

/**
 * @file KillingStreak.h
 * @brief Killing Streak: two critical Kill Commands in a row empower the next one. The leaves of KillingStreak.cpp.
 */

namespace Hunter
{
    struct Streak
    {
        uint32 crits;       ///< Kill Commands in a row that were critical
        bool lit;           ///< the second came: the buff goes up and the count starts anew
    };

    /// A critical one adds one and lights at two; any other starts anew.
    Streak NextStreak(uint32 crits, bool critical);

    /// Registers the two rows of the pet's blow and the proc refusals of the two buffs; answers 4.
    uint32 RegisterKillingStreak(SpellHandlerRegistry& registry);
}

#endif
