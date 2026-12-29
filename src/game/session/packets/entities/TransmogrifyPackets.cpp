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

#include "TransmogrifyPackets.h"
#include "WorldPacket.h"

bool ReadTransmogrifyRequest(WorldPacket& packet, TransmogrifyRequest& request, uint32 maxEntries)
{
    uint32 const count = packet.ReadBits(22);
    if (count > maxEntries)
    {
        return false;
    }

    request.entries.resize(count);
    for (TransmogrifyEntry& entry : request.entries)
    {
        packet.ReadGuidMask<0, 5, 6, 2, 3, 7, 4, 1>(entry.source);
    }
    packet.ReadGuidMask<7, 3, 5, 6, 1, 4, 0, 2>(request.npc);

    for (TransmogrifyEntry& entry : request.entries)
    {
        packet >> entry.itemId;
        packet.ReadGuidBytes<1, 5, 0, 4, 6, 7, 3, 2>(entry.source);
        packet >> entry.slot;
    }
    packet.ReadGuidBytes<7, 2, 5, 4, 3, 1, 6, 0>(request.npc);
    return true;
}
