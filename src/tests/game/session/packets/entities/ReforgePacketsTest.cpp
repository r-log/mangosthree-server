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

// CMSG_REFORGE_ITEM read in the order the 4.3.4 client writes it: the reforge id, the slot, the bag, the npc guid's
// presence bits, then its non-zero bytes, each with its low bit turned over.

#include "support/TestHarness.h"
#include "session/packets/entities/ReforgePackets.h"
#include "Opcodes.h"
#include "WorldPacket.h"

TEST(ReforgePackets_TheRequestIsReadInTheClientsOrder)
{
    // the npc guid's bytes, low to high: 11 00 33 44 00 66 77 F1
    WorldPacket packet(CMSG_REFORGE_ITEM, 32);
    packet << uint32(113) << uint32(10) << uint32(255);
    // bits of bytes 2,6,3,4,1,0,7,5: 1 1 1 0 0 1 1 1 -> byte 4 and byte 1 are zero
    packet << uint8(0xE7);
    // bytes 2,3,6,4,1,0,7,5, zero ones left out
    packet << uint8(0x32) << uint8(0x45) << uint8(0x76) << uint8(0x10) << uint8(0xF0) << uint8(0x67);

    ReforgeRequest const request = ReadReforgeRequest(packet);

    CHECK_EQ(request.reforgeId, 113u);
    CHECK_EQ(request.slot, 10u);
    CHECK_EQ(request.bag, 255u);
    CHECK_EQ(request.npc.GetRawValue(), uint64(0xF177660044330011ULL));
    CHECK_EQ(packet.rpos(), packet.size());
}
