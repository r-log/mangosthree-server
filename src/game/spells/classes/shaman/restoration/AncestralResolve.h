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

#ifndef MANGOSSERVER_SPELLS_CLASSES_SHAMAN_RESTORATION_ANCESTRALRESOLVE_H
#define MANGOSSERVER_SPELLS_CLASSES_SHAMAN_RESTORATION_ANCESTRALRESOLVE_H

#include "spells/classes/shaman/Shaman.h"

/**
 * @file AncestralResolve.h
 * @brief Ancestral Resolve (77829, 77830): the cut a casting shaman takes off every hit: the leaves of
 * AncestralResolve.cpp.
 *
 * The talent's text reads "Reduces damage taken while casting spells by 5 / 10%". The client data makes its one effect
 * an absorb of every school (misc 127) holding 5 or 10: the engine would spend that as points of damage, once, from
 * any hit. The absorb row replaces the spending: while the shaman casts or channels, the hit's remaining damage loses
 * the rank's percent and the cut shows as absorbed; the aura's amount is never lowered, so the passive stays.
 */

namespace Shaman
{
    /// Registers Ancestral Resolve's absorb rows (77829, 77830) on `registry`; answers 2, the rows registered.
    uint32 RegisterAncestralResolve(SpellHandlerRegistry& registry);

    /// What the talent takes off a hit of `remaining` damage: `percent` of it, rounded down; 0 for a hit or a percent
    /// of 0 or less, and the whole hit for a percent of 100 or more.
    int32 AncestralResolveCut(int32 remaining, int32 percent);
}

#endif
