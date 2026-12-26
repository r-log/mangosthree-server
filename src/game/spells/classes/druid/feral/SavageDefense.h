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

#ifndef MANGOSSERVER_SPELLS_CLASSES_DRUID_FERAL_SAVAGEDEFENSE_H
#define MANGOSSERVER_SPELLS_CLASSES_DRUID_FERAL_SAVAGEDEFENSE_H

#include "spells/classes/druid/Druid.h"

/**
 * @file SavageDefense.h
 * @brief Savage Defense (62600): a critical melee strike of a druid in Bear Form may raise a shield (62606) of a share
 * of his attack power, raised by the Feral mastery Savage Defender (77494). Tier 13's two pieces (105725) make a
 * critical Mangle (Bear) raise it surely while Pulverize's buff is up. Shields do not add up: a new one replaces the
 * rest of the held one unless it is smaller.
 */

namespace Druid
{
    uint32 RegisterSavageDefense(SpellHandlerRegistry& registry);

    /// The shield's points: `percent` of `attackPower`, raised by `masteryPercent`, rounded down; 0 below 0.
    int32 SavageDefenseAbsorb(float attackPower, int32 percent, float masteryPercent);

    /// The percent chance of one critical strike to raise the shield: the set's `setChance` for a Mangle (Bear) while
    /// Pulverize's buff is up, else the passive's `clientChance`. A `setChance` of 0 is no set.
    int32 SavageDefenseChance(int32 clientChance, bool pulverizeUp, bool mangleBear, int32 setChance);

    /// Whether a shield of `newAbsorb` replaces one that has `restOfOld` left.
    bool ReplacesShield(int32 newAbsorb, int32 restOfOld);
}

#endif
