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
 * @file VoidStoragePackets.cpp
 * @brief The void storage's request readers and answer builders.
 */

#include "VoidStoragePackets.h"
#include "entities/player/inventory/VoidStorageRules.h"
#include "Opcodes.h"
#include "WorldPacket.h"

#include <vector>

namespace VoidStoragePackets
{
    ObjectGuid ReadQuery(WorldPacket& packet)
    {
        ObjectGuid npc;
        packet.ReadGuidMask<4, 0, 5, 7, 6, 3, 1, 2>(npc);
        packet.ReadGuidBytes<5, 6, 3, 7, 1, 0, 4, 2>(npc);
        return npc;
    }

    ObjectGuid ReadUnlock(WorldPacket& packet)
    {
        ObjectGuid npc;
        packet.ReadGuidMask<4, 5, 3, 0, 2, 1, 7, 6>(npc);
        packet.ReadGuidBytes<7, 1, 2, 3, 5, 0, 6, 4>(npc);
        return npc;
    }

    SwapRequest ReadSwap(WorldPacket& packet)
    {
        SwapRequest request;
        ObjectGuid item;
        ObjectGuid& npc = request.npc;

        packet >> request.slot;

        npc[2] = packet.ReadBit();
        npc[4] = packet.ReadBit();
        npc[0] = packet.ReadBit();
        item[2] = packet.ReadBit();
        item[6] = packet.ReadBit();
        item[5] = packet.ReadBit();
        npc[1] = packet.ReadBit();
        npc[7] = packet.ReadBit();
        item[3] = packet.ReadBit();
        item[7] = packet.ReadBit();
        item[0] = packet.ReadBit();
        npc[6] = packet.ReadBit();
        npc[5] = packet.ReadBit();
        npc[3] = packet.ReadBit();
        item[1] = packet.ReadBit();
        item[4] = packet.ReadBit();

        packet.ReadByteSeq(npc[1]);
        packet.ReadByteSeq(item[3]);
        packet.ReadByteSeq(item[2]);
        packet.ReadByteSeq(item[4]);
        packet.ReadByteSeq(npc[3]);
        packet.ReadByteSeq(npc[0]);
        packet.ReadByteSeq(item[6]);
        packet.ReadByteSeq(item[1]);
        packet.ReadByteSeq(npc[5]);
        packet.ReadByteSeq(item[5]);
        packet.ReadByteSeq(npc[6]);
        packet.ReadByteSeq(item[0]);
        packet.ReadByteSeq(npc[2]);
        packet.ReadByteSeq(npc[7]);
        packet.ReadByteSeq(npc[4]);
        packet.ReadByteSeq(item[7]);

        request.item = item.GetRawValue();
        return request;
    }

    bool ReadTransfer(WorldPacket& packet, TransferRequest& request)
    {
        ObjectGuid& npc = request.npc;

        npc[1] = packet.ReadBit();
        uint32 const depositCount = packet.ReadBits(26);
        if (depositCount > VoidStorageRules::MAX_DEPOSITS)
        {
            return false;
        }

        std::vector<ObjectGuid> deposits(depositCount);
        for (ObjectGuid& guid : deposits)
        {
            packet.ReadGuidMask<4, 6, 7, 0, 1, 5, 3, 2>(guid);
        }

        npc[2] = packet.ReadBit();
        npc[0] = packet.ReadBit();
        npc[3] = packet.ReadBit();
        npc[5] = packet.ReadBit();
        npc[6] = packet.ReadBit();
        npc[4] = packet.ReadBit();

        uint32 const withdrawalCount = packet.ReadBits(26);
        if (withdrawalCount > VoidStorageRules::MAX_WITHDRAWALS)
        {
            return false;
        }

        std::vector<ObjectGuid> withdrawals(withdrawalCount);
        for (ObjectGuid& guid : withdrawals)
        {
            packet.ReadGuidMask<4, 7, 1, 0, 2, 3, 5, 6>(guid);
        }

        npc[7] = packet.ReadBit();

        for (ObjectGuid& guid : deposits)
        {
            packet.ReadGuidBytes<6, 1, 0, 2, 4, 5, 3, 7>(guid);
            request.deposits.push_back(guid.GetRawValue());
        }

        packet.ReadByteSeq(npc[5]);
        packet.ReadByteSeq(npc[6]);

        for (ObjectGuid& guid : withdrawals)
        {
            packet.ReadGuidBytes<3, 0, 1, 6, 2, 7, 5, 4>(guid);
            request.withdrawals.push_back(guid.GetRawValue());
        }

        packet.ReadByteSeq(npc[1]);
        packet.ReadByteSeq(npc[4]);
        packet.ReadByteSeq(npc[7]);
        packet.ReadByteSeq(npc[3]);
        packet.ReadByteSeq(npc[2]);
        packet.ReadByteSeq(npc[0]);
        return true;
    }

    void BuildFailed(WorldPacket& packet, uint8 reason)
    {
        packet.Initialize(SMSG_VOID_STORAGE_FAILED, 1);
        packet << uint8(reason);
    }

    void BuildTransferResult(WorldPacket& packet, uint32 result)
    {
        packet.Initialize(SMSG_VOID_TRANSFER_RESULT, 4);
        packet << uint32(result);
    }

    void BuildContents(WorldPacket& packet, std::vector<VoidStorageSlot> const& items)
    {
        packet.Initialize(SMSG_VOID_STORAGE_CONTENTS, 1 + items.size() * (2 + 16 + 4 * 4));
        packet.WriteBits(uint32(items.size()), 8);

        for (VoidStorageSlot const& held : items)
        {
            ObjectGuid const id(held.item.id);
            ObjectGuid const creator(held.item.creator);
            packet.WriteBit(creator[3]);
            packet.WriteBit(id[5]);
            packet.WriteBit(creator[6]);
            packet.WriteBit(creator[1]);
            packet.WriteBit(id[1]);
            packet.WriteBit(id[3]);
            packet.WriteBit(id[6]);
            packet.WriteBit(creator[5]);
            packet.WriteBit(creator[2]);
            packet.WriteBit(id[2]);
            packet.WriteBit(creator[4]);
            packet.WriteBit(id[0]);
            packet.WriteBit(id[4]);
            packet.WriteBit(id[7]);
            packet.WriteBit(creator[0]);
            packet.WriteBit(creator[7]);
        }
        packet.FlushBits();

        for (VoidStorageSlot const& held : items)
        {
            ObjectGuid const id(held.item.id);
            ObjectGuid const creator(held.item.creator);
            packet.WriteByteSeq(creator[3]);
            packet << uint32(held.item.suffixFactor);
            packet.WriteByteSeq(creator[4]);
            packet << uint32(held.slot);
            packet.WriteByteSeq(id[0]);
            packet.WriteByteSeq(id[6]);
            packet.WriteByteSeq(creator[0]);
            packet.WriteByteSeq(creator[1]);
            packet << uint32(held.item.randomProperty);
            packet.WriteByteSeq(id[4]);
            packet.WriteByteSeq(id[5]);
            packet.WriteByteSeq(id[2]);
            packet.WriteByteSeq(creator[2]);
            packet.WriteByteSeq(creator[6]);
            packet.WriteByteSeq(id[1]);
            packet.WriteByteSeq(id[3]);
            packet.WriteByteSeq(creator[5]);
            packet.WriteByteSeq(creator[7]);
            packet << uint32(held.item.entry);
            packet.WriteByteSeq(id[7]);
        }
    }

    void BuildTransferChanges(WorldPacket& packet, std::vector<VoidStorageSlot> const& added,
                              std::vector<uint64> const& removed)
    {
        packet.Initialize(SMSG_VOID_STORAGE_TRANSFER_CHANGES, 2 + added.size() * (2 + 16 + 4 * 4) + removed.size() * 9);
        packet.WriteBits(uint32(added.size()), 5);
        packet.WriteBits(uint32(removed.size()), 5);

        for (VoidStorageSlot const& held : added)
        {
            ObjectGuid const id(held.item.id);
            ObjectGuid const creator(held.item.creator);
            packet.WriteBit(creator[5]);
            packet.WriteBit(id[7]);
            packet.WriteBit(id[4]);
            packet.WriteBit(creator[7]);
            packet.WriteBit(creator[6]);
            packet.WriteBit(id[3]);
            packet.WriteBit(id[5]);
            packet.WriteBit(creator[4]);
            packet.WriteBit(creator[2]);
            packet.WriteBit(creator[0]);
            packet.WriteBit(creator[3]);
            packet.WriteBit(creator[1]);
            packet.WriteBit(id[2]);
            packet.WriteBit(id[0]);
            packet.WriteBit(id[1]);
            packet.WriteBit(id[6]);
        }

        for (uint64 raw : removed)
        {
            ObjectGuid const id(raw);
            packet.WriteGuidMask<1, 7, 3, 5, 6, 2, 4, 0>(id);
        }
        packet.FlushBits();

        for (uint64 raw : removed)
        {
            ObjectGuid const id(raw);
            packet.WriteGuidBytes<3, 1, 0, 2, 7, 5, 6, 4>(id);
        }

        for (VoidStorageSlot const& held : added)
        {
            ObjectGuid const id(held.item.id);
            ObjectGuid const creator(held.item.creator);
            packet << uint32(held.item.suffixFactor);
            packet.WriteByteSeq(id[6]);
            packet.WriteByteSeq(id[4]);
            packet.WriteByteSeq(creator[4]);
            packet.WriteByteSeq(id[2]);
            packet.WriteByteSeq(creator[1]);
            packet.WriteByteSeq(creator[3]);
            packet.WriteByteSeq(id[3]);
            packet.WriteByteSeq(creator[0]);
            packet.WriteByteSeq(id[0]);
            packet.WriteByteSeq(creator[6]);
            packet.WriteByteSeq(id[5]);
            packet.WriteByteSeq(creator[5]);
            packet.WriteByteSeq(creator[7]);
            packet << uint32(held.item.entry);
            packet.WriteByteSeq(id[1]);
            packet << uint32(held.slot);
            packet.WriteByteSeq(creator[2]);
            packet.WriteByteSeq(id[7]);
            packet << uint32(held.item.randomProperty);
        }
    }

    void BuildSwapResponse(WorldPacket& packet, uint64 first, uint32 firstSlot, uint64 second, uint32 secondSlot)
    {
        ObjectGuid const firstId(first);
        ObjectGuid const secondId(second);

        packet.Initialize(SMSG_VOID_ITEM_SWAP_RESPONSE, 2 + 2 * (8 + 4));

        // The four presence bits are inverted: a set bit says the value is not sent.
        packet.WriteBit(!second);
        packet.WriteBit(!first);
        if (first)
        {
            packet.WriteGuidMask<5, 2, 1, 4, 0, 6, 7, 3>(firstId);
        }
        packet.WriteBit(!second);
        if (second)
        {
            packet.WriteGuidMask<7, 3, 4, 0, 5, 1, 2, 6>(secondId);
        }
        packet.WriteBit(!first);
        packet.FlushBits();

        if (second)
        {
            packet.WriteGuidBytes<4, 6, 5, 2, 3, 1, 7, 0>(secondId);
        }
        if (first)
        {
            packet.WriteGuidBytes<6, 3, 5, 0, 1, 2, 4, 7>(firstId);
        }
        if (second)
        {
            packet << uint32(secondSlot);
        }
        if (first)
        {
            packet << uint32(firstSlot);
        }
    }
}
