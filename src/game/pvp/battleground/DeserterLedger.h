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

#ifndef MANGOS_DESERTERLEDGER_H
#define MANGOS_DESERTERLEDGER_H

/**
 * @file DeserterLedger.h
 * @brief The Deserter debuff owed to players removed from a battleground while offline.
 */

#include "Platform/Define.h"

#include <ctime>
#include <map>
#include <mutex>

namespace Deserter
{
    /// Seconds a disconnected player keeps his place in a battleground.
    static const uint32 OFFLINE_GRACE = 180;

    /// Who is owed the debuff, and since when. Kept in memory, as the battlegrounds are;
    /// locked, as each battleground is updated on its map's own thread.
    class Ledger
    {
        public:
            /// `guid` was removed at `now`.
            void Owe(uint64 guid, time_t now)
            {
                std::lock_guard<std::mutex> guard(m_lock);
                m_since[guid] = now;
            }

            /// The seconds of a debuff of `duration` seconds `guid` still has to serve at `now`, 0 when none.
            /// The debt is paid off by the call.
            uint32 Collect(uint64 guid, time_t now, uint32 duration)
            {
                std::lock_guard<std::mutex> guard(m_lock);
                std::map<uint64, time_t>::iterator itr = m_since.find(guid);
                if (itr == m_since.end())
                {
                    return 0;
                }

                time_t const served = now - itr->second;
                m_since.erase(itr);
                return served < time_t(duration) ? duration - uint32(served) : 0;
            }

        private:
            std::mutex m_lock;
            std::map<uint64, time_t> m_since;
    };
}

#endif
