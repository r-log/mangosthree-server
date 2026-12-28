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

/// The rows of the client requests answered with data or accepted with no reaction.

#include "support/TestHarness.h"
#include "session/OpcodeTable.h"
#include "session/WorldSession.h"
#include "Opcodes.h"
#include "WorldPacket.h"
#include "Auth/BigNumber.h"
#include "session/handlers/connection/ClientHandlers.h"
#include "session/handlers/entities/DeathHandlers.h"
#include "session/handlers/entities/VehicleHandlers.h"
#include "session/handlers/spells/SpellHandlers.h"

TEST(OpcodeDispatch_CooldownAndCemeteryRequestsAreBound)
{
    InitializeOpcodes();

    CHECK(opcodeTable[CMSG_REQUEST_CATEGORY_COOLDOWNS].handler == &OpcodeThunk<&SpellHandlers::HandleRequestCategoryCooldowns>);
    CHECK(opcodeTable[CMSG_REQUEST_CEMETERY_LIST].handler == &OpcodeThunk<&DeathHandlers::HandleRequestCemeteryList>);
    CHECK(opcodeTable[CMSG_SET_PREFERRED_CEMETERY].handler == &OpcodeThunk<&DeathHandlers::HandleSetPreferredCemetery>);
    CHECK_EQ(opcodeTable[CMSG_REQUEST_CATEGORY_COOLDOWNS].status, STATUS_LOGGEDIN);
    CHECK_EQ(opcodeTable[CMSG_REQUEST_CEMETERY_LIST].status, STATUS_LOGGEDIN);
    CHECK_EQ(opcodeTable[CMSG_SET_PREFERRED_CEMETERY].status, STATUS_LOGGEDIN);
}

TEST(OpcodeDispatch_RequestsWithNoReactionAreBoundAndRead)
{
    InitializeOpcodes();

    CHECK(opcodeTable[CMSG_ENABLE_NAGLE].handler == &OpcodeThunk<&WorldSession::Handle_NULL>);
    CHECK(opcodeTable[CMSG_USED_FOLLOW].handler == &OpcodeThunk<&WorldSession::Handle_NULL>);
    CHECK_EQ(opcodeTable[CMSG_LOG_DISCONNECT].status, STATUS_AUTHED);
    CHECK_EQ(opcodeTable[CMSG_ENABLE_NAGLE].status, STATUS_AUTHED);
    CHECK_EQ(opcodeTable[CMSG_SET_VEHICLE_REC_ID_ACK].status, STATUS_LOGGEDIN);

    WorldSession session(1, "dispatch", nullptr, nullptr, SEC_PLAYER, EXPANSION_CATA, 0, LOCALE_enUS, BigNumber());
    WorldPacket disconnect(CMSG_LOG_DISCONNECT, 4);
    disconnect << uint32(14);
    opcodeTable[CMSG_LOG_DISCONNECT].handler(session, disconnect);
    CHECK_EQ(disconnect.rpos(), disconnect.size());

    WorldPacket adjustment(CMSG_TIME_ADJUSTMENT_RESPONSE, 8);
    adjustment << uint32(1) << uint32(2);
    opcodeTable[CMSG_TIME_ADJUSTMENT_RESPONSE].handler(session, adjustment);
    CHECK_EQ(adjustment.rpos(), adjustment.size());

    WorldPacket failed(CMSG_TIME_SYNC_RESPONSE_FAILED, 4);
    failed << uint32(3);
    opcodeTable[CMSG_TIME_SYNC_RESPONSE_FAILED].handler(session, failed);
    CHECK_EQ(failed.rpos(), failed.size());

    WorldPacket vehicle(CMSG_SET_VEHICLE_REC_ID_ACK, 4);
    vehicle << uint32(4);
    opcodeTable[CMSG_SET_VEHICLE_REC_ID_ACK].handler(session, vehicle);
    CHECK_EQ(vehicle.rpos(), vehicle.size());
}
