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

#ifndef MANGOSSERVER_SPELLS_CLASSES_MAGE_FIRE_COMBUSTION_H
#define MANGOSSERVER_SPELLS_CLASSES_MAGE_FIRE_COMBUSTION_H

#include "spells/classes/mage/Mage.h"

#include <cstddef>

/**
 * @file Combustion.h
 * @brief The leaves Combustion.cpp defines for the files and tests that call them.
 */

namespace Mage
{
    /// One DoT's part of Combustion: its tick, its period, the bonus the caster takes on it at the target's low
    /// health (Spells::LowHealthDamageMultiplier), which the aura's stored tick does not hold, and the mastery
    /// multiplier the tick already holds.
    struct DotShare
    {
        int32 tick;                                 ///< the damage of one tick, as the aura holds it
        uint32 periodMs;                            ///< the time between ticks, as the aura holds it
        float lowHealthMultiplier = 1.0f;           ///< multiplies the share; 0 or below leaves it as it is
        float heldMastery = 1.0f;                   ///< divides the share; 0 or below leaves it as it is
        float resilienceKept = 1.0f;                ///< divides the share; 0 or below leaves it as it is
    };

    /// Combustion's tick: the per-second damage of the shares summed (each `tick * 1000 / periodMs`, times the share's
    /// `lowHealthMultiplier` and divided by its `heldMastery` and its `resilienceKept`), plus Ignite's share when `ignite` is given, which holds
    /// no mastery and takes no low-health multiplier, and is divided by its `resilienceKept`. `resilienceKept` is
    /// for a share of a hit (Ignite's, Frostfire Bolt's), which has lost that to resilience already: Combustion's ticks
    /// lose it again.
    /// Truncated to an integer once, after the sum. A share with a period of 0 adds nothing, and a sum below 0 is 0.
    /// Defined in Combustion.cpp.
    int32 CombustionTick(DotShare const* shares, size_t count, DotShare const* ignite);
}

#endif
