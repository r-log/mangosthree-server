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

#ifndef MANGOS_H_CEMETERIES
#define MANGOS_H_CEMETERIES

#include "Platform/Define.h"
#include "data/dbc/SharedDefines.h"

#include <utility>
#include <vector>

struct WorldSafeLocsEntry;

/// The graveyards of a zone as the world map lists them, and the one a player prefers. Defined with
/// the graveyard links, in ObjectMgrGraveyard.cpp.
namespace Cemeteries
{
    /// The top-level zone of an area or zone id: the zone graveyards are linked to.
    uint32 LinkZone(uint32 zoneId);

    /// Whether the graveyard `safeLocId` is linked to `zoneId` and serves `team`.
    bool Serves(uint32 safeLocId, uint32 zoneId, Team team);

    /// The graveyards linked to `zoneId` that serve `team`, among the ids below `idBound`, by id.
    std::vector<uint32> OfZone(uint32 zoneId, Team team, uint32 idBound);

    /// Where a spirit of the character `lowGuid` goes: the graveyard of `preferred` (a low guid and a
    /// graveyard id) when that character chose it and it serves `team` in `zoneId`, else `closest`.
    WorldSafeLocsEntry const* Choose(WorldSafeLocsEntry const* closest, std::pair<uint32, uint32> const& preferred,
                                     uint32 lowGuid, uint32 zoneId, Team team);
}

#endif
