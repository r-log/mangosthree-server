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

#ifndef MANGOSSERVER_SPELLS_CLASSES_MAGE_FIRE_IGNITE_H
#define MANGOSSERVER_SPELLS_CLASSES_MAGE_FIRE_IGNITE_H

#include "spells/classes/mage/Mage.h"

/**
 * @file Ignite.h
 * @brief The leaves Ignite.cpp defines for the files and tests that call them.
 */

namespace Mage
{
    /// Whether an Ignite crit in the server update `now` replaces the share of an earlier crit instead of adding to it:
    /// the victim's Ignite took its last share in that same update (`bankUpdate`, the update GameTime::GetGameTimeMS
    /// read then) and has not ticked since (`ticksLeft` is still the `bankTicks` it had then). Never for an Ignite no
    /// crit banked in (`bankTicks` 0). Defined in Ignite.cpp.
    bool IgniteMunches(uint32 bankUpdate, uint32 bankTicks, uint32 now, uint32 ticksLeft);

    /// The tick, before its caster's bonus, an Ignite whose share is replaced takes before the later crit's Ignite
    /// rolls it over: `leftover`, the damage the Ignite before that share had left, over the `ticksLeft` it has,
    /// truncated; 0 when it has no tick left. The later Ignite then carries that leftover and not the replaced share.
    /// Defined in Ignite.cpp.
    int32 IgniteMunchedTick(int32 leftover, uint32 ticksLeft);
}

#endif
