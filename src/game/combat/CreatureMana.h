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

#ifndef MANGOSSERVER_COMBAT_CREATUREMANA_H
#define MANGOSSERVER_COMBAT_CREATUREMANA_H

#include "Platform/Define.h"

class Creature;

/**
 * @file CreatureMana.h
 * @brief The mana a creature of its own regains in combat.
 *
 * A second of it is 0.001 + X * the client's gtRegenMPPerSpt ratio of its class and level, X standing for
 * spirit * sqrt(intellect) of that class at that level. It does not depend on the creature's maximum mana, rank or
 * spirit. Only paladin and mage creatures use mana; charmed and owned creatures and pets keep their own rule.
 */

namespace Combat
{
    /// The mana a second of a creature of this class and level, `ratio` being the client's gtRegenMPPerSpt value of
    /// them (of level 85 above it); 0 for a class that is not paladin or mage.
    float CreatureManaPerSecond(uint32 unitClass, uint32 level, float ratio);

    /// The mana a second `creature` regains in combat by the rule above; 0 where the rule is not its own: charmed,
    /// owned, a pet, no mana, or another class.
    float CreatureCombatManaRegen(Creature const& creature);

    /// Shows the client that rate in UNIT_FIELD_POWER_REGEN_FLAT_MODIFIER, as retail does; the interrupted one stays 0.
    void WriteCreatureManaRegen(Creature& creature);

    /// The whole points of a tick's `amount` together with the fraction `carry` kept from the ticks before it; the new
    /// fraction stays in `carry`. An amount of 0 or less comes back as it is.
    float CarryWholePoints(float amount, float& carry);
}

#endif
