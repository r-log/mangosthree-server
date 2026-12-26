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

#ifndef MANGOSSERVER_SPELLS_CLASSES_DRUID_RESTORATION_NATURESWARD_H
#define MANGOSSERVER_SPELLS_CLASSES_DRUID_RESTORATION_NATURESWARD_H

#include "spells/classes/druid/Druid.h"

/**
 * @file NaturesWard.h
 * @brief Nature's Ward (33881, 33882): the rows of NaturesWard.cpp.
 *
 * A hit or a damage tick of another unit that leaves the druid at or below half health has the rank's chance to cast
 * Rejuvenation on him for nothing, unless his own Rejuvenation already runs on him. The client's own proc never runs.
 */

namespace Druid
{
    /// Whether a unit at `health` of `maxHealth` lives through `damage` and is then at or below `percent` of it.
    bool WardCalls(uint32 health, uint32 maxHealth, uint32 damage, int32 percent);

    /// Registers Nature's Ward's check-proc and damage-taken rows on `registry`; answers 4, the rows registered.
    uint32 RegisterNaturesWard(SpellHandlerRegistry& registry);
}

#endif
