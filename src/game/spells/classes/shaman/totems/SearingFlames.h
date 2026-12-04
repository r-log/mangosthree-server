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

#ifndef MANGOSSERVER_SPELLS_CLASSES_SHAMAN_TOTEMS_SEARINGFLAMES_H
#define MANGOSSERVER_SPELLS_CLASSES_SHAMAN_TOTEMS_SEARINGFLAMES_H

#include "spells/classes/shaman/Shaman.h"

/**
 * @file SearingFlames.h
 * @brief Searing Flames (77655 to 77657): the chance, the DoT's word and its tick: the leaves of SearingFlames.cpp.
 *
 * The talent's text: Searing Totem's bolts have 33 / 67 / 100 percent to set the target aflame (77661), a DoT that
 * stacks to 5 and deals a fifth of the bolt's damage a stack, every 3 seconds for 15. SearingFlames.cpp registers an
 * after-hit row on the bolt (3606) that rolls the chance of the rank the totem's owner holds and casts the DoT as the
 * owner's own, writing the bolt's fifth into the holder's script word; and a periodic-tick row on the DoT that deals
 * that word a stack. The DoT's own amount has a scaling row, so a base point given to the cast would be ignored: the
 * word carries the amount instead.
 */

namespace Shaman
{
    /// Registers the after-hit row of Searing Bolt (3606) and the periodic-tick row of the DoT (77661) on `registry`;
    /// answers 2, the rows registered.
    uint32 RegisterSearingFlames(SpellHandlerRegistry& registry);

    /// The chance in percent of the highest rank held (`r1`, `r2`, `r3` for ranks 1 to 3; `p1`, `p2`, `p3` their
    /// percents); 0 with none.
    int32 SearingFlamesChance(bool r1, bool r2, bool r3, int32 p1, int32 p2, int32 p3);

    /// The DoT's per-stack tick: the word the holder holds, the bolt's fifth, when it is above 0, otherwise the
    /// engine's own amount.
    uint32 SearingFlamesTick(int32 word, uint32 stacks, uint32 engineAmount);

    /// The word a bolt of `boltDamage` writes into the DoT's holder: a fifth of it.
    int32 SearingFlamesWord(uint32 boltDamage);
}

#endif
