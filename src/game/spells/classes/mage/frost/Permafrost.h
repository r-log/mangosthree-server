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

#ifndef MANGOSSERVER_SPELLS_CLASSES_MAGE_FROST_PERMAFROST_H
#define MANGOSSERVER_SPELLS_CLASSES_MAGE_FROST_PERMAFROST_H

#include "spells/classes/mage/Mage.h"

/**
 * @file Permafrost.h
 * @brief The leaves Permafrost.cpp defines for the files and tests that call them.
 */

namespace Mage
{
    /// The part of a hit of `damage` Permafrost heals from: what reached the victim's health, `damage` capped at the
    /// `victimHealth` he had before the hit (no overkill). Defined in Permafrost.cpp.
    uint32 PermafrostBase(uint32 damage, uint32 victimHealth);

    /// The heal Permafrost gives the pet from `base` (Mage::PermafrostBase) at `percent`: base * percent / 100, rounded
    /// to the nearest point (the retail 4.3.4 sniff's heals are 15% of the hit rounded); 0 for a percent of 0 or
    /// below. Defined in Permafrost.cpp.
    int32 PermafrostHeal(uint32 base, int32 percent);
}

#endif
