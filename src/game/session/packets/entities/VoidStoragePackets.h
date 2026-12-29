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

/// The void storage's packets, in the bit and byte order of the 4.3.4 client's writers and readers.
/// A storage id travels as a guid does.

#ifndef MANGOS_H_VOIDSTORAGEPACKETS
#define MANGOS_H_VOIDSTORAGEPACKETS

#include "Utilities/ObjectGuid.h"
#include "entities/player/inventory/VoidStorage.h"

#include <vector>

class WorldPacket;

namespace VoidStoragePackets
{
    struct SwapRequest
    {
        ObjectGuid npc;
        uint64 item = 0;    ///< a storage id
        uint32 slot = 0;
    };

    struct TransferRequest
    {
        ObjectGuid npc;
        std::vector<uint64> deposits;       ///< item guids
        std::vector<uint64> withdrawals;    ///< storage ids
    };

    /// CMSG_QUERY_VOID_STORAGE: the npc.
    ObjectGuid ReadQuery(WorldPacket& packet);

    /// CMSG_UNLOCK_VOID_STORAGE: the npc.
    ObjectGuid ReadUnlock(WorldPacket& packet);

    /// CMSG_SWAP_VOID_ITEM.
    SwapRequest ReadSwap(WorldPacket& packet);

    /// CMSG_VOID_STORAGE_TRANSFER. False, the rest unread and nothing allocated, when a list is
    /// longer than a request may be.
    bool ReadTransfer(WorldPacket& packet, TransferRequest& request);

    /// SMSG_VOID_STORAGE_FAILED.
    void BuildFailed(WorldPacket& packet, uint8 reason);

    /// SMSG_VOID_TRANSFER_RESULT.
    void BuildTransferResult(WorldPacket& packet, uint32 result);

    /// SMSG_VOID_STORAGE_CONTENTS.
    void BuildContents(WorldPacket& packet, std::vector<VoidStorageSlot> const& items);

    /// SMSG_VOID_STORAGE_TRANSFER_CHANGES: at most 31 of each.
    void BuildTransferChanges(WorldPacket& packet, std::vector<VoidStorageSlot> const& added,
                              std::vector<uint64> const& removed);

    /// SMSG_VOID_ITEM_SWAP_RESPONSE: the item moved and its slot, and the item it traded places
    /// with and that one's slot. An id of 0 leaves that item and its slot out; both 0 refuses.
    void BuildSwapResponse(WorldPacket& packet, uint64 first, uint32 firstSlot, uint64 second, uint32 secondSlot);
}

#endif
