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

#ifndef MANGOSSERVER_SPELLS_CLASSES_HUNTER_PETS_ROAROFSACRIFICE_H
#define MANGOSSERVER_SPELLS_CLASSES_HUNTER_PETS_ROAROFSACRIFICE_H

#include "spells/classes/hunter/Hunter.h"

/**
 * @file RoarOfSacrifice.h
 * @brief Roar of Sacrifice (53480): the row of RoarOfSacrifice.cpp.
 *
 * Of every hit and damage tick the protected unit takes, the pet that gave the aura takes the aura's percent too, as
 * the client's damage spell 67481. The protected unit's own damage stays.
 */

namespace Hunter
{
    /// The share of `damage` the pet takes at `percent`.
    uint32 RoarShare(uint32 damage, int32 percent);

    /// Registers Roar of Sacrifice's damage-taken row on `registry`; answers 1, the rows registered.
    uint32 RegisterRoarOfSacrifice(SpellHandlerRegistry& registry);
}

#endif
