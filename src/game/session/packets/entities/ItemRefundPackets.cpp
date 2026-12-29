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

/**
 * @file ItemRefundPackets.cpp
 * @brief The item refund's packets.
 */

#include "ItemRefundPackets.h"
#include "Opcodes.h"
#include "WorldPacket.h"

namespace ItemRefundPackets
{
    ObjectGuid ReadItem(WorldPacket& packet)
    {
        ObjectGuid item;
        packet >> item;
        return item;
    }

    void BuildInfo(WorldPacket& packet, ObjectGuid item, uint32 playedTime, ItemRefundRules::Cost const& cost)
    {
        packet.Initialize(SMSG_SET_ITEM_PURCHASE_DATA, 1 + 8 + 4 + 4 * 5 * 2 + 4 * 5 * 2 + 4 + 4);
        packet.WriteGuidMask<3, 5, 7, 6, 2, 4, 0, 1>(item);
        packet.WriteGuidBytes<7>(item);
        packet << uint32(playedTime);
        for (ItemRefundRules::Part const& part : cost.items)
        {
            packet << uint32(part.count);
            packet << uint32(part.id);
        }
        packet.WriteGuidBytes<6, 4, 3, 2>(item);
        for (ItemRefundRules::Part const& part : cost.currencies)
        {
            packet << uint32(part.count);
            packet << uint32(part.id);
        }
        packet.WriteGuidBytes<1, 5>(item);
        packet << uint32(0);                                // flags: 1 would hide the time left
        packet.WriteGuidBytes<0>(item);
        packet << uint32(cost.money);
    }

    void BuildResult(WorldPacket& packet, ObjectGuid item, ItemRefundRules::Result result, ItemRefundRules::Cost const* cost)
    {
        packet.Initialize(SMSG_ITEM_PURCHASE_REFUND_RESULT, 2 + 4 * 21 + 8 + 1);
        packet.WriteGuidMask<4, 5, 1, 6, 7, 0, 3, 2>(item);
        packet.WriteBit(cost != NULL);
        packet.FlushBits();
        if (cost)
        {
            for (ItemRefundRules::Part const& part : cost->currencies)
            {
                packet << uint32(part.count);
                packet << uint32(part.id);
            }
            packet << uint32(cost->money);
            for (ItemRefundRules::Part const& part : cost->items)
            {
                packet << uint32(part.count);
                packet << uint32(part.id);
            }
        }
        packet.WriteGuidBytes<0, 3, 1, 6, 4, 2, 7, 5>(item);
        packet << uint8(result);
    }

    void BuildExpired(WorldPacket& packet, ObjectGuid item)
    {
        packet.Initialize(SMSG_ITEM_EXPIRE_PURCHASE_REFUND, 1 + 8);
        packet.WriteGuidMask<3, 0, 5, 4, 6, 2, 1, 7>(item);
        packet.WriteGuidBytes<1, 0, 3, 4, 7, 6, 5, 2>(item);
    }
}
