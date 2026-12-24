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

#ifndef MANGOSSERVER_SPELLS_CLASSES_PALADIN_PROTECTION_ARDENTDEFENDER_H
#define MANGOSSERVER_SPELLS_CLASSES_PALADIN_PROTECTION_ARDENTDEFENDER_H

#include "spells/classes/paladin/Paladin.h"

/**
 * @file ArdentDefender.h
 * @brief Ardent Defender (31850): the cut it takes off every hit, the leaves of ArdentDefender.cpp.
 *
 * The client's text reads "Reduce damage taken by $s1% for $d. While Ardent Defender is active, the next attack that
 * would otherwise kill you will instead cause you to be healed for $s2% of your maximum health.": the first effect is
 * an absorb of every school holding 20, the second holds the 15. The engine would spend the first as a pool of 20
 * points and drop the aura at the first hit, so ArdentDefender.cpp registers an absorb row that takes the 20% off the
 * hit's remaining damage and answers the call: the aura's amount is never lowered and the hit does not remove it. The
 * save is the death-prevention row of 31850 (spells/data/tables/DamageTables.cpp), which the engine decides on after
 * the split damage.
 *
 * Order of the absorbs, settled: auras are asked in the order shields are spent. A hit an earlier shield absorbs whole
 * never reaches Ardent Defender; a shield after it gets the 80% that is left. Mana shields and split damage come after
 * the loop and take their share of what is left after the 20%. The save is asked last, with the damage left by all of
 * those: only a hit that would still kill triggers it. With Guardian Spirit up too, the older of the two one-use saves
 * is the one that saves; Ardent Defender has taken its 20% of that hit either way and stays up when it was not chosen.
 */

namespace Paladin
{
    /// Registers Ardent Defender's absorb row (31850) on `registry`; answers 1, the rows registered.
    uint32 RegisterArdentDefender(SpellHandlerRegistry& registry);

    /// What Ardent Defender takes off a hit of `remaining` damage: `percent` of it, rounded down; 0 for a hit or a
    /// percent of 0 or less, and the whole hit for a percent of 100 or more.
    int32 ArdentDefenderCut(int32 remaining, int32 percent);
}

#endif
