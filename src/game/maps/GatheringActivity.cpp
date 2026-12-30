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

/**
 * @file GatheringActivity.cpp
 * @brief The gatherers' rule: who counts as gathering steadily, and how long a taken node waits then.
 */

#include "GatheringActivity.h"

#include <algorithm>
#include <deque>
#include <iterator>
#include <memory>

#include "GridMap.h"
#include "Map.h"
#include "Utilities/ObjectGuid.h"
#include "Utilities/WorldClock.h"
#include "data/dbc/DBCStores.h"
#include "data/dbc/SharedDefines.h"
#include "data/hooks/GameConfig.h"
#include "data/stores/GameObjectTemplateStore.h"
#include "entities/gameobject/GameObject.h"

GatheringActivity& Map::Gathering()
{
    if (!m_gathering)
    {
        m_gathering = std::make_shared<GatheringActivity>();
    }
    return *m_gathering;
}

uint32 GatheringActivity::RespawnDelay(uint32 normal, uint32 players, Rule const& rule)
{
    if (!rule.normalPlayers || players <= rule.normalPlayers)
    {
        return normal;
    }
    uint32 const shortened = uint32(uint64(normal) * rule.normalPlayers / players);
    return std::max(shortened, std::min(rule.minDelay, normal));
}

void GatheringActivity::AddPick(uint64 player, uint32 zone, uint32 skill, time_t now, Rule const& rule)
{
    // once a minute, forget those whose newest pick has left the window
    if (now - m_swept >= 60)
    {
        m_swept = now;
        for (auto itr = m_picks.begin(); itr != m_picks.end();)
        {
            itr = now - itr->second.back() > time_t(rule.window) ? m_picks.erase(itr) : std::next(itr);
        }
    }

    std::deque<time_t>& picks = m_picks[Key(zone, skill, player)];
    picks.push_back(now);
    while (picks.size() > kPicksKept || now - picks.front() > time_t(rule.window))
    {
        picks.pop_front();
    }
}

uint32 GatheringSkillOf(GameObjectInfo const& info)
{
    if (info.type == GAMEOBJECT_TYPE_FISHINGHOLE)
    {
        return SKILL_FISHING;
    }
    if (info.type != GAMEOBJECT_TYPE_CHEST)
    {
        return 0;
    }
    LockEntry const* lock = sLockStore.LookupEntry(info.GetLockId());
    if (!lock)
    {
        return 0;
    }
    for (int i = 0; i < MAX_LOCK_CASE; ++i)
    {
        if (lock->Type[i] == LOCK_KEY_SKILL)
        {
            SkillType const skill = SkillByLockType(LockType(lock->Index[i]));
            if (skill == SKILL_MINING || skill == SKILL_HERBALISM)
            {
                return skill;
            }
        }
    }
    return 0;
}

GatheringActivity::Rule GatheringRuleFromConfig()
{
    return { sGameConfig.getConfig(CONFIG_UINT32_GATHERING_CROWD_WINDOW),
             sGameConfig.getConfig(CONFIG_UINT32_GATHERING_CROWD_PICKS),
             sGameConfig.getConfig(CONFIG_UINT32_GATHERING_CROWD_SUSTAIN),
             sGameConfig.getConfig(CONFIG_UINT32_GATHERING_CROWD_NORMAL_PLAYERS),
             sGameConfig.getConfig(CONFIG_UINT32_GATHERING_CROWD_MIN_DELAY) };
}

void NoteGatheringPick(GameObject const& node, ObjectGuid player)
{
    uint32 const skill = GatheringSkillOf(*node.GetGOInfo());
    if (!skill || node.GetMap()->Instanceable() || !sGameConfig.getConfig(CONFIG_BOOL_GATHERING_CROWD_RESPAWN))
    {
        return;
    }
    uint32 const zone = node.GetTerrain()->GetZoneId(node.Where().X(), node.Where().Y(), node.Where().Z());
    node.GetMap()->Gathering().AddPick(player.GetRawValue(), zone, skill, WorldClock::NowUnix(),
                                       GatheringRuleFromConfig());
}

uint32 GatheringRespawnDelay(GameObject const& node, uint32 normal)
{
    uint32 const skill = GatheringSkillOf(*node.GetGOInfo());
    if (!skill || node.GetMap()->Instanceable() || !sGameConfig.getConfig(CONFIG_BOOL_GATHERING_CROWD_RESPAWN))
    {
        return 0;
    }
    Map* map = node.GetMap();
    uint32 const zone = node.GetTerrain()->GetZoneId(node.Where().X(), node.Where().Y(), node.Where().Z());
    GatheringActivity::Rule const rule = GatheringRuleFromConfig();
    uint32 const players = map->Gathering().CountSteady(zone, skill, WorldClock::NowUnix(), rule, [map, zone](uint64 raw)
    {
        WorldObject* there = map->GetWorldObject(ObjectGuid(raw));      // a player on this map, in world
        return there && there->GetTerrain()->GetZoneId(there->Where().X(), there->Where().Y(), there->Where().Z()) == zone;
    });
    uint32 const delay = GatheringActivity::RespawnDelay(normal, players, rule);
    return delay < normal ? delay : 0;
}
