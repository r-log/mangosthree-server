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

#ifndef MANGOSSERVER_SPELLS_CLASSES_DRUID_PETS_WILDMUSHROOM_H
#define MANGOSSERVER_SPELLS_CLASSES_DRUID_PETS_WILDMUSHROOM_H

#include "Utilities/ObjectGuid.h"
#include "spells/classes/druid/Druid.h"

#include <vector>

/**
 * @file WildMushroom.h
 * @brief Wild Mushroom (88747), its creature (47649) and Wild Mushroom: Detonate (88751).
 *
 * The druid keeps no list: his mushrooms are the creatures around him that name him as their summoner, so nothing of
 * his holds a mushroom and a mushroom holds him by guid alone.
 */

namespace Druid
{
    /// A mushroom that stands around its druid; `spent` once it was detonated.
    struct Mushroom
    {
        ObjectGuid guid;
        bool spent;
    };

    /// The mushrooms to take away so that `most` stand: the oldest first (a map gives each new creature a higher
    /// counter). A spent one is neither counted nor taken.
    std::vector<ObjectGuid> MushroomsOver(std::vector<Mushroom> const& standing, uint32 most);

    /// The rows of Wild Mushroom and its detonation, and the mushroom's creature AI; answers 3.
    uint32 RegisterWildMushroom(SpellHandlerRegistry& registry);
}

#endif
