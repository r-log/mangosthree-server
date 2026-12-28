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

/// Offering more gold than one holds is refused as a failed trade naming the reason: status 31 with the inventory
/// result, which the client prints.

#include "support/TestHarness.h"
#include "Auth/BigNumber.h"
#include "entities/player/Player.h"
#include "entities/player/interaction/TradeData.h"
#include "data/world/ItemPrototype.h"
#include "data/dbc/SharedDefines.h"
#include "session/WorldSession.h"
#include "Opcodes.h"
#include "WorldPacket.h"

#include <vector>

namespace
{
    /// A player with its update fields allocated, seated on its session, in no world.
    class TradingPlayer : public Player
    {
        public:
            explicit TradingPlayer(WorldSession& session) : Player(&session), m_seat(session)
            {
                Object::_Create(1, 0, HIGHGUID_PLAYER);
                session.SetPlayer(this);
            }

            ~TradingPlayer()
            {
                m_seat.SetPlayer(nullptr);
                delete[] m_uint32Values;
                m_uint32Values = NULL;
            }

        private:
            WorldSession& m_seat;
    };

    void Keep(void* context, WorldPacket const& packet)
    {
        static_cast<std::vector<WorldPacket>*>(context)->push_back(packet);
    }
}

TEST(TradeGold_MoreThanHeldFailsTheTradeForNotEnoughMoney)
{
    std::vector<WorldPacket> sent;
    WorldSession session(1, "trader", nullptr, nullptr, SEC_PLAYER, EXPANSION_CATA, 0, LOCALE_enUS, BigNumber());
    session.SetSocketlessSink(&Keep, &sent);
    TradingPlayer player(session);

    TradeData trade(&player, &player);
    trade.SetMoney(1000);

    CHECK_EQ(uint32(sent.size()), 1u);
    if (sent.size() != 1)
    {
        return;
    }
    WorldPacket& data = sent[0];
    CHECK_EQ(uint32(data.GetOpcode()), uint32(SMSG_TRADE_STATUS));
    CHECK_EQ(uint32(data.size()), 9u);                     // status bits, item id, inventory result
    if (data.size() != 9)
    {
        return;
    }
    data.ReadBit();
    CHECK_EQ(data.ReadBits(5), uint32(TRADE_STATUS_FAILED));
    data.rpos(5);
    uint32 result;
    data >> result;
    CHECK_EQ(result, uint32(EQUIP_ERR_NOT_ENOUGH_MONEY));
}
