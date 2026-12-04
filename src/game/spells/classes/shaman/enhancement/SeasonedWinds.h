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

#ifndef MANGOSSERVER_SPELLS_CLASSES_SHAMAN_ENHANCEMENT_SEASONEDWINDS_H
#define MANGOSSERVER_SPELLS_CLASSES_SHAMAN_ENHANCEMENT_SEASONEDWINDS_H

#include "spells/classes/shaman/Shaman.h"

/**
 * @file SeasonedWinds.h
 * @brief Seasoned Winds (16086, 16544): the resistance a Wind Shear that interrupts a cast gives: the leaves of
 * SeasonedWinds.cpp.
 *
 * The talent's text reads "when you successfully interrupt an enemy spellcast with Wind Shear, you gain N resistance
 * to that spell's magical school for 10 sec", with N the player level L at or below 70, L + 5 (L - 70) up to 80 and
 * L + 5 (L - 70) + 7 (L - 80) above, rank 1 giving the floor of the half (195 and 97 at level 85). Five spells carry the
 * resistance, one for each magical school (97618 Fire, 97619 Frost, 97620 Nature, 97621 Arcane, 97622 Shadow: the
 * school is the misc value of each one's effect 0, a resistance of 0 in the data). SeasonedWinds.cpp registers a
 * pre-hit row on Wind Shear (57994), which asks the hit's cast which schools it is about to interrupt and casts the
 * matching spell at the shaman, and an aura-amount row on the five spells that sets the amount from the shaman's level
 * and held rank (the data's 0 is no amount). Holy and Physical have no spell, so an interrupt of one gives nothing.
 */

namespace Shaman
{
    /// Registers Wind Shear's pre-hit row and the five resistance spells' aura-amount rows on `registry`; answers 6, the
    /// rows registered.
    uint32 RegisterSeasonedWinds(SpellHandlerRegistry& registry);

    /// The resistance of the talent at the shaman's `level`: the floor of the half of it for rank 1 (`rankTwo` false).
    int32 SeasonedWindsAmount(uint32 level, bool rankTwo);

    /// The resistance spell of the one school bit `school` (SpellSchoolMask: 4 Fire, 8 Nature, 16 Frost, 32 Shadow, 64
    /// Arcane), found by the misc value of the five spells' effect 0; 0 for any other value (Physical, Holy, a mask of
    /// several bits, none).
    uint32 SeasonedWindsSpell(uint32 school);
}

#endif
