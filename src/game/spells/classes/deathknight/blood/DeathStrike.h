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

#ifndef MANGOSSERVER_SPELLS_CLASSES_DEATHKNIGHT_DEATHSTRIKE_H
#define MANGOSSERVER_SPELLS_CLASSES_DEATHKNIGHT_DEATHSTRIKE_H

#include "spells/classes/deathknight/DeathKnight.h"

/**
 * @file DeathStrike.h
 * @brief Death Strike's heal: the ids and leaves of DeathStrike.cpp.
 *
 * Death Strike (49998) heals the death knight for 20 percent of the damage he sustained during the preceding 5 seconds
 * (the chain amplitude of its first effect), at least 7 percent of his maximum health (its third effect), whether or
 * not the strike lands. Dark Succor (101568) raises that minimum to its own amount outside Blood Presence and is used
 * up, the talent not raising it (assumed). Improved Death Strike's third effect raises the share of the damage, not the
 * minimum. The damage is recorded on the holder of Death Strike Enabler (89832), which only death knights have. The
 * heal's exact number also makes the Blood Shield (BloodShield.cpp).
 */

namespace DeathKnight
{
    /// Registers the enabler's damage-taken row and Death Strike's after-cast row; answers 2, the rows registered.
    uint32 RegisterDeathStrike(SpellHandlerRegistry& registry);

    /// The larger of `percent` of what he lost, raised by `talentPercent`, and `floorPercent` of his maximum health.
    /// Exact, the fraction kept; never below 0 or above what a cast's base points hold.
    double DeathStrikeHeal(uint32 lost, uint32 maxHealth, float percent, int32 floorPercent, int32 talentPercent);

    uint32 const DEATH_STRIKE = 49998;
    uint32 const DEATH_STRIKE_HEAL = 45470;
    uint32 const DEATH_STRIKE_ENABLER = 89832;
    uint32 const DARK_SUCCOR = 101568;
    /// The span the client's text names: "during the preceding 5 sec".
    uint32 const DEATH_STRIKE_WINDOW_MS = 5000;
}

#endif
