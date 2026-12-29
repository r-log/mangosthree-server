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

/// The item refund's packets, in the bit and byte order of the 4.3.4 client's readers.

#ifndef MANGOS_H_ITEMREFUNDPACKETS
#define MANGOS_H_ITEMREFUNDPACKETS

#include "Utilities/ObjectGuid.h"
#include "entities/item/ItemRefund.h"

class WorldPacket;

namespace ItemRefundPackets
{
    /// CMSG_GET_ITEM_PURCHASE_DATA and CMSG_ITEM_PURCHASE_REFUND: the item.
    ObjectGuid ReadItem(WorldPacket& packet);

    /// SMSG_SET_ITEM_PURCHASE_DATA: the price, and the buyer's played time at the purchase, from
    /// which the client counts the limit. The currency counts are the ones the client shows.
    void BuildInfo(WorldPacket& packet, ObjectGuid item, uint32 playedTime, ItemRefundRules::Cost const& cost);

    /// SMSG_ITEM_PURCHASE_REFUND_RESULT: the price given back comes with a success only.
    void BuildResult(WorldPacket& packet, ObjectGuid item, ItemRefundRules::Result result, ItemRefundRules::Cost const* cost);

    /// SMSG_ITEM_EXPIRE_PURCHASE_REFUND: the client forgets the item's purchase.
    void BuildExpired(WorldPacket& packet, ObjectGuid item);
}

#endif
