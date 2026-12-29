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

/// The void storage's packets, byte for byte in the orders of the 4.3.4 client's writers and readers,
/// with guids and ids that hold zero bytes, which are not sent.

#include "support/TestHarness.h"
#include "session/packets/entities/VoidStoragePackets.h"
#include "Opcodes.h"
#include "WorldPacket.h"

#include <initializer_list>
#include <string>
#include <vector>

namespace
{
    // Bytes, low first: 2a 00 00 ab d4 00 00 f1 and on.
    uint64 const kNpc = uint64(0xF13000D4AB00002AULL);
    uint64 const kId1 = uint64(0x0000000000000105ULL);
    uint64 const kId2 = uint64(0x0102000000030000ULL);
    uint64 const kItem1 = uint64(0x4000000000001200ULL);
    uint64 const kItem2 = uint64(0x40000000000000FFULL);
    uint64 const kMaker = uint64(0x0000000000F00001ULL);

    WorldPacket FromHex(uint16 opcode, std::string const& hex)
    {
        WorldPacket packet(opcode, hex.size() / 2);
        for (size_t i = 0; i < hex.size(); i += 2)
        {
            packet << uint8(std::stoul(hex.substr(i, 2), nullptr, 16));
        }
        return packet;
    }

    std::string Hex(WorldPacket const& packet)
    {
        return testing::BytesToHex(packet.contents(), packet.size());
    }

    VoidStorageSlot Held(uint32 slot, uint64 id, uint64 creator, uint32 entry, int32 property, uint32 seed)
    {
        VoidStorageSlot held;
        held.slot = slot;
        held.item.id = id;
        held.item.creator = creator;
        held.item.entry = entry;
        held.item.randomProperty = property;
        held.item.suffixFactor = seed;
        return held;
    }
}

TEST(VoidStoragePackets_QueryAndUnlockReadTheNpc)
{
    WorldPacket query = FromHex(CMSG_QUERY_VOID_STORAGE, "dc31aaf02bd5");
    CHECK_EQ(VoidStoragePackets::ReadQuery(query).GetRawValue(), kNpc);
    CHECK_EQ(query.rpos(), query.size());

    WorldPacket unlock = FromHex(CMSG_UNLOCK_VOID_STORAGE, "b3f0aa2b31d5");
    CHECK_EQ(VoidStoragePackets::ReadUnlock(unlock).GetRawValue(), kNpc);
    CHECK_EQ(unlock.rpos(), unlock.size());
}

TEST(VoidStoragePackets_SwapReadsSlotNpcAndItem)
{
    WorldPacket packet = FromHex(CMSG_SWAP_VOID_ITEM, "4f000000795402aa2b0331f0d500");
    VoidStoragePackets::SwapRequest const request = VoidStoragePackets::ReadSwap(packet);
    CHECK_EQ(request.slot, 79u);
    CHECK_EQ(request.npc.GetRawValue(), kNpc);
    CHECK_EQ(request.item, kId2);
    CHECK_EQ(packet.rpos(), packet.size());
}

TEST(VoidStoragePackets_TransferReadsBothLists)
{
    WorldPacket packet = FromHex(CMSG_VOID_STORAGE_TRANSFER, "00000045060d8000004609301341fe41310400030200d5f0aa2b");
    VoidStoragePackets::TransferRequest request;
    CHECK(VoidStoragePackets::ReadTransfer(packet, request));
    CHECK_EQ(request.npc.GetRawValue(), kNpc);
    CHECK_EQ(request.deposits.size(), 2u);
    CHECK_EQ(request.withdrawals.size(), 2u);
    if (request.deposits.size() == 2 && request.withdrawals.size() == 2)
    {
        CHECK_EQ(request.deposits[0], kItem1);
        CHECK_EQ(request.deposits[1], kItem2);
        CHECK_EQ(request.withdrawals[0], kId1);
        CHECK_EQ(request.withdrawals[1], kId2);
    }
    CHECK_EQ(packet.rpos(), packet.size());
}

TEST(VoidStoragePackets_TransferRefusesACountPastNine)
{
    // A clear npc bit, then 10 deposits: nothing more is read and nothing allocated.
    WorldPacket packet(CMSG_VOID_STORAGE_TRANSFER, 4);
    packet.WriteBit(0);
    packet.WriteBits(uint32(10), 26);
    packet.FlushBits();

    VoidStoragePackets::TransferRequest request;
    CHECK(!VoidStoragePackets::ReadTransfer(packet, request));
    CHECK(request.deposits.empty());

    WorldPacket withdrawals(CMSG_VOID_STORAGE_TRANSFER, 8);
    withdrawals.WriteBit(0);
    withdrawals.WriteBits(uint32(0), 26);
    withdrawals.WriteBits(uint32(0), 6);                    // the npc's other mask bits
    withdrawals.WriteBits(uint32(0x3FFFFFF), 26);
    withdrawals.FlushBits();

    VoidStoragePackets::TransferRequest second;
    CHECK(!VoidStoragePackets::ReadTransfer(withdrawals, second));
    CHECK(second.withdrawals.empty());
}

TEST(VoidStoragePackets_FailedAndResult)
{
    WorldPacket packet;
    VoidStoragePackets::BuildFailed(packet, 1);
    CHECK_EQ(packet.GetOpcode(), SMSG_VOID_STORAGE_FAILED);
    CHECK_STR(Hex(packet), "01");

    VoidStoragePackets::BuildTransferResult(packet, 7);
    CHECK_EQ(packet.GetOpcode(), SMSG_VOID_TRANSFER_RESULT);
    CHECK_STR(Hex(packet), "07000000");
}

TEST(VoidStoragePackets_Contents)
{
    WorldPacket packet;
    VoidStoragePackets::BuildContents(packet, { Held(0, kId1, kMaker, 6948, 12, 77), Held(79, kId2, 0, 2361, -5, 0x1234) });
    CHECK_EQ(packet.GetOpcode(), SMSG_VOID_STORAGE_CONTENTS);
    CHECK_STR(Hex(packet), "02089202444d0000000000000004000c000000f100241b0000341200004f00000003fbffffff023909000000");

    VoidStoragePackets::BuildContents(packet, {});
    CHECK_STR(Hex(packet), "00");
}

TEST(VoidStoragePackets_TransferChanges)
{
    WorldPacket packet;
    VoidStoragePackets::BuildTransferChanges(packet, { Held(0, kId1, kMaker, 6948, 12, 77) }, { kId2, 7 });
    CHECK_EQ(packet.GetOpcode(), SMSG_VOID_STORAGE_TRANSFER_CHANGES);
    CHECK_STR(Hex(packet), "088031930040020003064d0000000004241b00000000000000f10c000000");
}

TEST(VoidStoragePackets_SwapResponseWithInvertedPresenceBits)
{
    WorldPacket packet;
    VoidStoragePackets::BuildSwapResponse(packet, kId1, 0, kId2, 79);
    CHECK_EQ(packet.GetOpcode(), SMSG_VOID_ITEM_SWAP_RESPONSE);
    CHECK_STR(Hex(packet), "0a106003020004004f00000000000000");

    VoidStoragePackets::BuildSwapResponse(packet, kId2, 5, 0, 0);
    CHECK_STR(Hex(packet), "91a003020005000000");

    VoidStoragePackets::BuildSwapResponse(packet, 0, 0, 0, 0);
    CHECK_STR(Hex(packet), "f0");
}
