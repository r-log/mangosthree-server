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

#ifndef MANGOSSERVER_SPELLS_CLASSES_PALADIN_HOLY_LASTWORD_H
#define MANGOSSERVER_SPELLS_CLASSES_PALADIN_HOLY_LASTWORD_H

#include "spells/classes/paladin/Paladin.h"

/**
 * @file LastWord.h
 * @brief Last Word (20234, 20235, Holy): the leaf of LastWord.cpp.
 *
 * The client's text reads "Gives your Word of Glory a $s1% increased critical chance when used on targets with 35% or
 * less health." The first effect of each rank is a dummy holding 30 or 60. A crit-chance row on Word of Glory (85673)
 * adds that amount to the chance of its direct heal on a target whose health is 35 percent of its maximum or less
 * ("35% or less": exactly 35 percent counts). The row compares the health the target holds as the heal rolls, which is
 * before the heal lands, not the aura state (set by the unit's update only). The heal over time is not "used on" a
 * target: its ticks roll as HEAL with the context's periodic marker, and the row leaves them their own chance.
 */

namespace Paladin
{
    /// Registers Last Word's crit-chance row on 85673 on `registry`; answers 1, the row registered.
    uint32 RegisterLastWord(SpellHandlerRegistry& registry);

    /// The crit chance a heal gains: `amount` (the rank's effect, 30 or 60) when `health` is 35 percent of `maxHealth`
    /// or less (exactly 35 percent counts), else 0; an `amount` of 0 or below adds nothing, and so does a tick of the heal
    /// over time (`periodic`, the context's marker).
    int32 LastWordBonus(uint32 health, uint32 maxHealth, int32 amount, bool periodic);
}

#endif
