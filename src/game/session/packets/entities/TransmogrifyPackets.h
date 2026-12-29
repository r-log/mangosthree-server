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

#ifndef MANGOS_H_TRANSMOGRIFYPACKETS
#define MANGOS_H_TRANSMOGRIFYPACKETS

#include "Platform/Define.h"
#include "Utilities/ObjectGuid.h"

#include <vector>

class WorldPacket;

/// One slot of a transmogrification request: the source item and its entry, both zero to undo.
struct TransmogrifyEntry
{
    uint32 itemId = 0;
    ObjectGuid source;
    uint32 slot = 0;
};

struct TransmogrifyRequest
{
    ObjectGuid npc;
    std::vector<TransmogrifyEntry> entries;
};

/// Reads CMSG_TRANSMOGRIFY_ITEMS. False, with the rest unread, when it claims more than `maxEntries`.
bool ReadTransmogrifyRequest(WorldPacket& packet, TransmogrifyRequest& request, uint32 maxEntries);

#endif
