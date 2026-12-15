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

#ifndef MANGOSSERVER_SPELLS_CLASSES_WARRIOR_LASTSTAND_H
#define MANGOSSERVER_SPELLS_CLASSES_WARRIOR_LASTSTAND_H

#include "spells/classes/warrior/Warrior.h"

/**
 * @file LastStand.h
 * @brief Last Stand's health: the leaves of LastStand.cpp.
 *
 * The 4.3.4 client's text of Last Stand (12975) reads "Temporarily grants you $s1% of your maximum health for $12976d.
 * After the effect expires, the health is lost." Its one effect is a dummy of 30 (the percent), and the aura it casts
 * (12976, 20 seconds) is a maximum health aura whose own value is 0, so the cast carries the amount. LastStand.cpp
 * registers one row, at the dummy-effect hook of 12975: the warrior casts 12976 at himself, triggered, with the
 * percent of his maximum health the effect holds as its first effect's amount.
 */

namespace Warrior
{
    /// Registers the dummy-effect row of Last Stand on `registry`; answers the rows registered (1).
    uint32 RegisterLastStand(SpellHandlerRegistry& registry);

    /// Last Stand (12975, the cast) and the maximum health aura it puts on him (12976).
    uint32 const LAST_STAND = 12975;
    uint32 const LAST_STAND_HEALTH = 12976;

    /// The health 12976 adds: `percent` percent of `maxHealth`, the fraction cut off; 0 for a percent of 0 or less.
    int32 LastStandHealth(uint32 maxHealth, int32 percent);
}

#endif
