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

#ifndef MANGOSSERVER_SPELLS_CLASSES_SHAMAN_ELEMENTAL_LAVABURST_H
#define MANGOSSERVER_SPELLS_CLASSES_SHAMAN_ELEMENTAL_LAVABURST_H

#include "spells/classes/shaman/Shaman.h"

/**
 * @file LavaBurst.h
 * @brief Lava Burst (51505) and its overload copy (77451): the crit row of LavaBurst.cpp.
 *
 * The 4.3.4 text reads "If your Flame Shock is on the target, Lava Burst will deal a critical strike": a victim that
 * holds the shaman's own Flame Shock (8050) makes the hit's crit chance certain. The copy the Elemental overload casts
 * (77451) carries the same text, and takes the same row.
 */

namespace Shaman
{
    /// Registers the crit-chance rows of Lava Burst (51505) and of its overload copy (77451) on `registry`; answers 2,
    /// the rows registered.
    uint32 RegisterLavaBurst(SpellHandlerRegistry& registry);

    /// Whether the hit is a sure crit: the victim holds the shaman's Flame Shock.
    bool LavaBurstCrits(bool flameShocked);
}

#endif
