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

#ifndef MANGOSSERVER_SPELLS_CLASSES_WARLOCK_SOULHARVEST_H
#define MANGOSSERVER_SPELLS_CLASSES_WARLOCK_SOULHARVEST_H

#include "spells/classes/warlock/Warlock.h"

/**
 * @file SoulHarvest.h
 * @brief Soul Harvest (79268, and 101976, its twin in the client's data): the Soul Shards its channel gives: the
 * leaves of SoulHarvest.cpp.
 *
 * The client's text reads "regenerating $o2% health and ${$101977m1*3} soul shards over $d": the aura's effect 1
 * heals 5% of maximum health every second for 9 s, which the engine's generic tick already does, and the shards are
 * 101977's energize of one, three times over the nine seconds. The aura's effect 0 is a dummy tick of the same second
 * (the client holds no third effect for the shard). SoulHarvest.cpp registers two rows, the periodic-tick rows of the
 * two ids: the tick of effect 0 counts itself in the holder's script word (AuraHandle::ScriptWord) and, on every
 * third (SoulHarvestGivesShard), the warlock casts 101977 at himself, triggered; every other tick, and the tick of
 * effect 1, are left to the engine. The retail 4.3.4 sniff (build 15595, 2012-05-28), packets 91214 to 167992, shows
 * a warlock's shards holding their value for minutes, so nothing here regenerates a shard with time.
 */

namespace Warlock
{
    /// Registers Soul Harvest's rows on `registry`: the periodic-tick rows of 79268 and 101976; answers 2, the rows
    /// registered.
    uint32 RegisterSoulHarvest(SpellHandlerRegistry& registry);

    /// Whether the tick `tick` (counted from 1 at the first tick of a holder) of Soul Harvest's dummy effect gives a
    /// shard: the third, sixth and ninth, "3 soul shards over 9 sec" with a tick every second. A tick past the ninth
    /// (a hasted channel ticks ten or more times in its nine seconds) and a tick that is no third gives none, so a
    /// channel gives three shards at the most.
    bool SoulHarvestGivesShard(int32 tick);
}

#endif
