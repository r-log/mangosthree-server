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

#ifndef MANGOSSERVER_SPELLS_CLASSES_HUNTER_MARKSMANSHIP_IMPROVEDSTEADYSHOT_H
#define MANGOSSERVER_SPELLS_CLASSES_HUNTER_MARKSMANSHIP_IMPROVEDSTEADYSHOT_H

#include "Platform/Define.h"

/**
 * @file ImprovedSteadyShot.h
 * @brief Improved Steady Shot (53221, 53222, 53224): two Steady Shots in a row give the haste of 53220.
 */

class SpellHandlerRegistry;
struct LaunchContext;
struct SpellEntry;

namespace Hunter
{
    /// The Steady Shots in a row after one more cast: `complete` when it ends a pair, and `count` is then 0 again.
    struct SteadyPair
    {
        int32 count;
        bool complete;
    };

    /// `count` Steady Shots in a row before a cast that is `steady` when it is a Steady Shot.
    SteadyPair SteadyPairAfter(int32 count, bool steady);

    /// Whether a cast of `spell` breaks a pair: a ranged-class hunter shot of his own, not Steady Shot, not Auto Shot.
    bool BreaksSteadyPair(SpellEntry const& spell);

    /// A Steady Shot goes off: counted on his Improved Steady Shot, and the second in a row casts 53220. Nothing
    /// without the talent.
    void CountSteadyShot(LaunchContext& ctx);

    /// Registers the talent's and the buff's rows; answers the number registered.
    uint32 RegisterImprovedSteadyShot(SpellHandlerRegistry& registry);
}

#endif
