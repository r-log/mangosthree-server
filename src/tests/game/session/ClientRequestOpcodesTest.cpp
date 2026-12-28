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
