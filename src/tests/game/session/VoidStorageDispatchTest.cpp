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

/// The void storage's opcode rows: each request on its own handler's thunk, the only slot so bound.

#include "support/TestHarness.h"
#include "session/OpcodeTable.h"
#include "session/handlers/entities/VoidStorageHandlers.h"
#include "Opcodes.h"

TEST(OpcodeDispatch_VoidStorageRowsHoldTheirHandlersThunks)
{
    InitializeOpcodes();

    struct Row { OpcodesList opcode; void (*thunk)(WorldSession&, WorldPacket&); };
    Row const rows[] =
    {
        { CMSG_UNLOCK_VOID_STORAGE, &OpcodeThunk<&VoidStorageHandlers::HandleUnlock> },
        { CMSG_QUERY_VOID_STORAGE, &OpcodeThunk<&VoidStorageHandlers::HandleQuery> },
        { CMSG_SWAP_VOID_ITEM, &OpcodeThunk<&VoidStorageHandlers::HandleSwap> },
        { CMSG_VOID_STORAGE_TRANSFER, &OpcodeThunk<&VoidStorageHandlers::HandleTransfer> }
    };

    for (Row const& row : rows)
    {
        CHECK(opcodeTable[row.opcode].handler == row.thunk);
        CHECK_EQ(opcodeTable[row.opcode].status, STATUS_LOGGEDIN);
        CHECK_EQ(opcodeTable[row.opcode].packetProcessing, PROCESS_THREADUNSAFE);

        int slots = 0;
        for (uint32 i = 0; i < NUM_MSG_TYPES; ++i)
        {
            slots += opcodeTable[i].handler == row.thunk ? 1 : 0;
        }
        CHECK_EQ(slots, 1);
    }
}
