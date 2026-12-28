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

#ifndef MANGOSSERVER_SPELLS_GROUNDAURAS_H
#define MANGOSSERVER_SPELLS_GROUNDAURAS_H

#include "Platform/Define.h"
#include "entities/unit/UnitDefines.h"

/**
 * @file GroundAuras.h
 * @brief When a ground effect (a DynamicObject: Flamestrike, Ice Trap, Desecration) gives a unit in it its aura.
 *
 * The ground asks a unit that walks into it at once. A unit that lost the aura and stayed inside is asked again at the
 * ground's next pulse: in a retail 4.3.4 capture an Ice Trap's slow came back 968 ms after a rogue's trinket freed him
 * and 250 ms after a druid used Dash, both still inside, and an Explosive Trap was refused by a death knight's
 * Anti-Magic Shell every 1.2 seconds while he stood in it.
 */

namespace Spells
{
    /**
     * @brief Whether a ground that still reaches a unit gives it the aura again after its removal for `mode`.
     *
     * Not after a replacement: the ground would push the later aura off in turn, and two grounds would take turns at
     * every update. Not after the end of its time either, which is the end of the ground's own.
     *
     * @param mode Why the aura was removed.
     * @return True if the unit gets the aura again at the ground's next update.
     */
    constexpr bool GroundGivesAgain(AuraRemoveMode mode)
    {
        return mode != AURA_REMOVE_BY_STACK && mode != AURA_REMOVE_BY_EXPIRE;
    }

    /// The time between two pulses of a ground, counted from when it was laid.
    constexpr uint32 kGroundPulseMs = 1000;

    /**
     * @brief Runs a ground's pulse clock on by `diffMs`.
     *
     * @param clockMs The time since the last pulse; kept by the caller and wound back at a pulse.
     * @return True if the ground pulses now.
     */
    constexpr bool GroundPulses(uint32& clockMs, uint32 diffMs)
    {
        clockMs += diffMs;
        if (clockMs < kGroundPulseMs)
        {
            return false;
        }
        clockMs %= kGroundPulseMs;
        return true;
    }

    /**
     * @brief Whether a unit resists every harmful spell of a school, so that no harmful ground takes hold of it.
     *
     * @param attackerHitChance The unit's change of its attackers' chance to hit with the school
     *                          (SPELL_AURA_MOD_ATTACKER_SPELL_HIT_CHANCE), in percent: -200 under Cloak of Shadows.
     * @return True if no attacker's spell can hit it.
     */
    constexpr bool NoGroundTakesHold(int32 attackerHitChance)
    {
        return attackerHitChance <= -100;
    }
}

#endif
