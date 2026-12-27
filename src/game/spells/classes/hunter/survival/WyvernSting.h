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

#ifndef MANGOSSERVER_SPELLS_CLASSES_HUNTER_SURVIVAL_WYVERNSTING_H
#define MANGOSSERVER_SPELLS_CLASSES_HUNTER_SURVIVAL_WYVERNSTING_H

#include "spells/classes/hunter/Hunter.h"
#include "entities/unit/UnitDefines.h"

/**
 * @file WyvernSting.h
 * @brief Wyvern Sting (19386): the damage (24131) the sleeper wakes into, and Noxious Stings (53295, 53296), which puts
 * a dispeller to sleep for part of the time that was left. The dispeller's sleep does no damage when it ends.
 */

namespace Hunter
{
    /// Whether the sleeper wakes into the sting's damage: by damage, at its end or when the sleep is cancelled; not by a
    /// dispel, a newer aura in its place or death.
    bool WyvernStingBites(AuraRemoveMode mode);

    /// The dispeller's sleep: `percent` percent of the time left, truncated; 0 when either is not above 0.
    int32 WyvernStingBacklash(int32 leftMs, int32 percent);

    /// Registers the aura-remove row of 19386 on `registry`; answers 1, the rows registered.
    uint32 RegisterWyvernSting(SpellHandlerRegistry& registry);
}

#endif
