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

/// CMSG_OPT_OUT_OF_LOOT carries one byte.

#include "support/TestHarness.h"
#include "Auth/BigNumber.h"
#include "session/WorldSession.h"
#include "session/handlers/social/GroupHandlers.h"
#include "Opcodes.h"
#include "WorldPacket.h"

TEST(OptOutOfLoot_ReadsTheOneByteTheClientSends)
{
    WorldSession session(1, "viewer", nullptr, nullptr, SEC_PLAYER, EXPANSION_CATA, 0, LOCALE_enUS, BigNumber());
    WorldPacket data(CMSG_OPT_OUT_OF_LOOT, 1);
    data << uint8(0);

    bool read = true;
    try
    {
        GroupHandlers::HandleOptOutOfLoot(session, data);
    }
    catch (ByteBufferException const&)
    {
        read = false;
    }

    CHECK(read);
    CHECK_EQ(uint32(data.rpos()), 1u);
}
