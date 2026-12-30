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

#ifndef MANGOS_H_GATHERINGACTIVITY
#define MANGOS_H_GATHERINGACTIVITY

#include <ctime>
#include <deque>
#include <map>
#include <tuple>

#include "Platform/Define.h"

class GameObject;
class ObjectGuid;
struct GameObjectInfo;

/**
 * @brief Who gathers steadily on a map, so that nodes come back sooner while many do.
 *
 * A pick is a vein or herb a player emptied, or a fishing pool he took the last catch of. A player counts for a zone
 * and a profession while he is in the zone and has at least Rule::minPicks picks of it there in the last Rule::window
 * seconds, the first of those at least Rule::sustain seconds old. Every map holds its own and only its own thread
 * touches it, so there is no lock.
 * A player's picks older than the window are dropped, and no more than kPicksKept are held for him.
 */
class GatheringActivity
{
    public:
        struct Rule
        {
            uint32 window;          ///< seconds a pick counts for
            uint32 minPicks;        ///< picks within the window
            uint32 sustain;         ///< seconds the oldest of them must be old
            uint32 normalPlayers;   ///< so many steady gatherers leave the normal delay
            uint32 minDelay;        ///< seconds the delay is never cut under
        };

        /// More than a player can pick in 15 minutes at a cast and a loot each.
        static constexpr size_t kPicksKept = 256;

        /// The delay in seconds with `players` steady gatherers: normal x normalPlayers / players above that number,
        /// not under the smaller of minDelay and normal, never over normal.
        static uint32 RespawnDelay(uint32 normal, uint32 players, Rule const& rule);

        void AddPick(uint64 player, uint32 zone, uint32 skill, time_t now, Rule const& rule);

        /// The steady gatherers of `skill` in `zone`; `isThere(player)` says whether one is in the zone now.
        template<typename There>
        uint32 CountSteady(uint32 zone, uint32 skill, time_t now, Rule const& rule, There isThere) const
        {
            uint32 steady = 0;
            for (auto itr = m_picks.lower_bound(Key(zone, skill, 0));
                 itr != m_picks.end() && std::get<0>(itr->first) == zone && std::get<1>(itr->first) == skill; ++itr)
            {
                uint32 picks = 0;
                time_t oldest = now;
                for (time_t const at : itr->second)
                {
                    if (at <= now && now - at <= time_t(rule.window))
                    {
                        ++picks;
                        oldest = at < oldest ? at : oldest;
                    }
                }
                if (picks && picks >= rule.minPicks && now - oldest >= time_t(rule.sustain) &&
                    isThere(std::get<2>(itr->first)))
                {
                    ++steady;
                }
            }
            return steady;
        }

        /// How many players and professions have picks held.
        size_t Size() const { return m_picks.size(); }
        void Clear() { m_picks.clear(); }

    private:
        typedef std::tuple<uint32, uint32, uint64> Key;    ///< zone, skill, player

        std::map<Key, std::deque<time_t>> m_picks;
        time_t m_swept = 0;
};

/// The gathering skill a game object stands for: mining or herbalism as its lock asks, fishing for a pool; 0 else.
uint32 GatheringSkillOf(GameObjectInfo const& info);

/// The rule as mangosd.conf sets it.
GatheringActivity::Rule GatheringRuleFromConfig();

/// Records a pick when `node` is a vein, herb or pool; call as the player releases it emptied.
void NoteGatheringPick(GameObject const& node, ObjectGuid player);

/// The shortened respawn delay of a node just taken, whose own is `normal` seconds; 0 when it stays as it is.
uint32 GatheringRespawnDelay(GameObject const& node, uint32 normal);

#endif
