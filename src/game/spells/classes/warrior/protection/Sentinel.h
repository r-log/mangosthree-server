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

#ifndef MANGOSSERVER_SPELLS_CLASSES_WARRIOR_SENTINEL_H
#define MANGOSSERVER_SPELLS_CLASSES_WARRIOR_SENTINEL_H

#include "spells/classes/warrior/Warrior.h"

/**
 * @file Sentinel.h
 * @brief Sentinel's extra rage from a white swing at an enemy that is not targeting him: the leaves of
 * Sentinel.cpp.
 *
 * The 4.3.4 client's text of Sentinel (29144) reads "Increases your total Stamina by $s1% and your block chance by
 * $s3%. You also generate $s2% additional Rage from attacking targets that are not targeting you." Its first and third
 * effects are the stat and the block chance; the second is a dummy aura holding 50. The aura's proc flags are 4 (his
 * white melee hits) and the world database's proc row takes every white swing that pays rage (a hit, a critical, a
 * dodge, a parry or a block). The row on the second effect adds the effect's percent of the rage the swing itself paid
 * (its hand's base attack time over the rage income, halved for the off hand: combat/Rage.h) when the swing had no
 * spell (a special attack's proc carries one) and its victim is not targeting him (a victim with no target is not).
 * The text names no hand, and the client's proc flag 4 takes both hands' white swings, so the off hand pays too: half
 * of its own swing's rage, by its own base attack time.
 */

namespace Warrior
{
    /// Registers the on-proc row of Sentinel on `registry`; answers the rows registered (1).
    uint32 RegisterSentinel(SpellHandlerRegistry& registry);

    /// Sentinel (29144), the passive of the Protection tree.
    uint32 const SENTINEL = 29144;

    /// The rage (tenths) `percent` percent more of a swing that paid `swingRage` gives, the fraction cut off; 0 for a
    /// percent of 0 or less.
    uint32 SentinelBonus(uint32 swingRage, int32 percent);
}

#endif
