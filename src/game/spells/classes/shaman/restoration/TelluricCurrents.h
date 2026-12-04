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

#ifndef MANGOSSERVER_SPELLS_CLASSES_SHAMAN_RESTORATION_TELLURICCURRENTS_H
#define MANGOSSERVER_SPELLS_CLASSES_SHAMAN_RESTORATION_TELLURICCURRENTS_H

#include "spells/classes/shaman/Shaman.h"

/**
 * @file TelluricCurrents.h
 * @brief Telluric Currents (82984, 82988): the mana a Lightning Bolt returns: the leaves of TelluricCurrents.cpp.
 *
 * Effect 0 of each rank holds the percent (20, 40) and procs on a Lightning Bolt hit with damage (the proc row's mask
 * word 0 0x1; the overload copy does not fit). The row casts 82987, an energize with base 0, at the shaman with that
 * percent of the damage the event carries: the damage after absorbs, a crit its whole amount.
 */

namespace Shaman
{
    /// Registers Telluric Currents' on-proc rows (82984, 82988) on `registry`; answers 2, the rows registered.
    uint32 RegisterTelluricCurrents(SpellHandlerRegistry& registry);

    /// The mana a hit of `damage` returns at `percent`: `percent` x `damage` / 100, truncated; 0 for a percent or a
    /// damage of 0.
    int32 TelluricMana(int32 percent, uint32 damage);
}

#endif
