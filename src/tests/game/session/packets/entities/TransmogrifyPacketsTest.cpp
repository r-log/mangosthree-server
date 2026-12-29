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

/// CMSG_TRANSMOGRIFY_ITEMS as the 4.3.4 client writes it: the count in 22 bits, a mask byte per entry and
/// one for the npc, then each entry's item id, guid bytes and slot, and the npc's guid bytes last. A guid
/// byte of zero is left out and the others are sent XOR 1.

#include "support/TestHarness.h"
#include "session/packets/entities/TransmogrifyPackets.h"
#include "Opcodes.h"
#include "WorldPacket.h"

namespace
{
    /// Writes the guid bytes named in `order` that are not zero, as the client does.
    void PutBytes(WorldPacket& packet, uint64 guid, int const (&order)[8])
    {
        for (int index : order)
        {
            if (uint8 byte = uint8(guid >> (index * 8)))
            {
                packet << uint8(byte ^ 1);
            }
        }
    }

    void PutMask(WorldPacket& packet, uint64 guid, int const (&order)[8])
    {
        for (int index : order)
        {
            packet.WriteBit(uint8(guid >> (index * 8)) != 0);
        }
    }

    int const ITEM_MASK[8] = { 0, 5, 6, 2, 3, 7, 4, 1 };
    int const NPC_MASK[8] = { 7, 3, 5, 6, 1, 4, 0, 2 };
    int const ITEM_BYTES[8] = { 1, 5, 0, 4, 6, 7, 3, 2 };
    int const NPC_BYTES[8] = { 7, 2, 5, 4, 3, 1, 6, 0 };
}

TEST(TransmogrifyPackets_ReadsTheClientsOrder)
{
    uint64 const npc = UI64LIT(0xF1300D4A00000007);
    uint64 const item = UI64LIT(0x4000000600050403);

    WorldPacket packet(CMSG_TRANSMOGRIFY_ITEMS, 64);
    packet.WriteBits(2, 22);
    PutMask(packet, item, ITEM_MASK);
    PutMask(packet, 0, ITEM_MASK);
    PutMask(packet, npc, NPC_MASK);
    packet.FlushBits();
    packet << uint32(49623);
    PutBytes(packet, item, ITEM_BYTES);
    packet << uint32(15);
    packet << uint32(0);
    packet << uint32(4);
    PutBytes(packet, npc, NPC_BYTES);

    TransmogrifyRequest request;
    REQUIRE(ReadTransmogrifyRequest(packet, request, 12));
    CHECK_EQ(request.npc.GetRawValue(), npc);
    REQUIRE(request.entries.size() == 2);
    CHECK_EQ(request.entries[0].itemId, 49623u);
    CHECK_EQ(request.entries[0].source.GetRawValue(), item);
    CHECK_EQ(request.entries[0].slot, 15u);
    CHECK_EQ(request.entries[1].itemId, 0u);
    CHECK(!request.entries[1].source);
    CHECK_EQ(request.entries[1].slot, 4u);
    CHECK_EQ(packet.rpos(), packet.size());
}

TEST(TransmogrifyPackets_RefusesMoreEntriesThanThereAreSlots)
{
    WorldPacket packet(CMSG_TRANSMOGRIFY_ITEMS, 8);
    packet.WriteBits(13, 22);
    packet.FlushBits();

    TransmogrifyRequest request;
    CHECK(!ReadTransmogrifyRequest(packet, request, 12));
    CHECK(request.entries.empty());

    WorldPacket huge(CMSG_TRANSMOGRIFY_ITEMS, 8);
    huge.WriteBits((1 << 22) - 1, 22);
    huge.FlushBits();
    CHECK(!ReadTransmogrifyRequest(huge, request, 12));
    CHECK(request.entries.empty());
}
