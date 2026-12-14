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

#ifndef MANGOSSERVER_SPELLS_CLASSES_WARRIOR_BLOODCRAZE_H
#define MANGOSSERVER_SPELLS_CLASSES_WARRIOR_BLOODCRAZE_H

#include "spells/classes/warrior/Warrior.h"

/**
 * @file BloodCraze.h
 * @brief Blood Craze's heal: the leaves of BloodCraze.cpp.
 *
 * The 4.3.4 client's text of Blood Craze (16487, 16489, 16492 hold the proc; they trigger 16488, 16490, 16491) reads
 * "After taking any damage, you have a $16492h% chance to regenerate ${$16491m1/2}% of your total Health over $16491d":
 * the heal is half of the first effect's 6 (the halving is typed here from the text) as a percent of his maximum
 * health, spread over the ticks of the buff (five, every 1000 ms over 5000 ms), so 0.6% of his maximum health a second.
 * Ranks 1 and 2 cast 16488 and 16490, whose first effects hold 2 and 4 (0.2% and 0.4% a tick, the same hook); like
 * 16491 they have no SpellCategories row (2461, 2462). The buff's aura (OBS_MOD_HEALTH) ticks a percent of his maximum
 * health a tick by its own amount, which is ten times the text: its tick is set here. The 15595 data has no
 * SpellCategories row for 16491 (2463 is missing), so its damage class is none and the healing bonus returns before its
 * own DoT step: Field Dressing's +20% (84580, whose two modifiers carry the buff's class mask) is applied once here, as
 * arms/SecondWind.cpp does for Second Wind; the healing received (Field Dressing's own effect, 6%) still comes at the
 * tick. The retail 4.3.4 sniff (build 15595, 2012-05-28) shows 112 casts of 16491 and 361 ticks, the median of them
 * 0.765% of his maximum health = 0.6% x 1.2 x 1.06.
 */

namespace Warrior
{
    /// Registers the tick rows of Blood Craze's three buffs on `registry`; answers 3, the rows registered.
    uint32 RegisterBloodCraze(SpellHandlerRegistry& registry);

    /// Blood Craze's buffs, the heals the proc casts: rank 1 (16487, 1% over 5 seconds), rank 2 (16489, 2%) and rank 3
    /// (16492, 3%).
    uint32 const BLOOD_CRAZE_BUFF_RANK_1 = 16488;
    uint32 const BLOOD_CRAZE_BUFF_RANK_2 = 16490;
    uint32 const BLOOD_CRAZE_BUFF = 16491;

    /// The divisor the text's $16491m1/2 puts on the first effect's points.
    uint32 const BLOOD_CRAZE_HALVING = 2;

    /// One tick of the heal: `percent` of `maxHealth`, halved, over `ticks`, the fraction cut off; 0 for no ticks and
    /// for a percent of 0 or less.
    int32 BloodCrazeTick(uint32 maxHealth, int32 percent, uint32 ticks);
}

#endif
