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
 * @file ObjectMgrAreaTrigger.cpp
 * @brief ObjectMgr's area-trigger teleport destinations and the go-back and map-entrance trigger lookups.
 */

#include <list>
#include "ObjectMgr.h"
#include "Database/DatabaseEnv.h"
#include "Utilities/Singleton.h"
#include "data/dbc/DBCStores.h"
#include "Log/Log.h"
#include "Utilities/ProgressBar.h"
#include "persistence/world/maps/MapDataRepository.h"
#include "data/stores/AreaTriggerStore.h"

/**
 * @brief Loads area trigger teleport destinations and access requirements.
 */
void ObjectMgr::LoadAreaTriggerTeleports()
{
    m_areaTriggers->ClearTeleports();                        // need for reload case

    uint32 count = 0;

    std::vector<AreaTriggerTeleportRow> rows = MapDataRepository::QueryAreaTriggerTeleports();
    if (rows.empty())
    {
        BarGoLink bar(1);
        bar.step();
        sLog.outString(">> Loaded %u area trigger teleport definitions", count);
        sLog.outString();
        return;
    }

    BarGoLink bar(rows.size());

    for (AreaTriggerTeleportRow const& row : rows)
    {
        bar.step();

        ++count;

        uint32 Trigger_ID = row.id;

        AreaTrigger at;

        at.requiredLevel        = row.requiredLevel;
        at.requiredItem         = row.requiredItem;
        at.requiredItem2        = row.requiredItem2;
        at.heroicKey            = row.heroicKey;
        at.heroicKey2           = row.heroicKey2;
        at.requiredQuest        = row.requiredQuestDone;
        at.requiredQuestHeroic  = row.requiredQuestDoneHeroic;
        at.target_mapId         = row.targetMap;
        at.target_X             = row.targetPositionX;
        at.target_Y             = row.targetPositionY;
        at.target_Z             = row.targetPositionZ;
        at.target_Orientation   = row.targetOrientation;

        AreaTriggerEntry const* atEntry = sAreaTriggerStore.LookupEntry(Trigger_ID);
        if (!atEntry)
        {
            sLog.outErrorDb("Table `areatrigger_teleport` has area trigger (ID:%u) not listed in `AreaTrigger.dbc`.", Trigger_ID);
            continue;
        }

        if (at.requiredItem)
        {
            ItemPrototype const* pProto = GetItemPrototype(at.requiredItem);
            if (!pProto)
            {
                sLog.outError("Table `areatrigger_teleport` has nonexistent key item %u for trigger %u, removing key requirement.", at.requiredItem, Trigger_ID);
                at.requiredItem = 0;
            }
        }

        if (at.requiredItem2)
        {
            ItemPrototype const* pProto = GetItemPrototype(at.requiredItem2);
            if (!pProto)
            {
                sLog.outError("Table `areatrigger_teleport` has nonexistent second key item %u for trigger %u, remove key requirement.", at.requiredItem2, Trigger_ID);
                at.requiredItem2 = 0;
            }
        }

        if (at.heroicKey)
        {
            ItemPrototype const* pProto = GetItemPrototype(at.heroicKey);
            if (!pProto)
            {
                sLog.outError("Table `areatrigger_teleport` has nonexistent heroic key item %u for trigger %u, remove key requirement.", at.heroicKey, Trigger_ID);
                at.heroicKey = 0;
            }
        }

        if (at.heroicKey2)
        {
            ItemPrototype const* pProto = GetItemPrototype(at.heroicKey2);
            if (!pProto)
            {
                sLog.outError("Table `areatrigger_teleport` has nonexistent heroic second key item %u for trigger %u, remove key requirement.", at.heroicKey2, Trigger_ID);
                at.heroicKey2 = 0;
            }
        }

        if (at.requiredQuest)
        {
            if (!m_quests->Find(at.requiredQuest))
            {
                sLog.outErrorDb("Table `areatrigger_teleport` has nonexistent required quest %u for trigger %u, remove quest done requirement.", at.requiredQuest, Trigger_ID);
                at.requiredQuest = 0;
            }
        }

        if (at.requiredQuestHeroic)
        {
            if (!m_quests->Find(at.requiredQuestHeroic))
            {
                sLog.outErrorDb("Table `areatrigger_teleport` has nonexistent required heroic quest %u for trigger %u, remove quest done requirement.", at.requiredQuestHeroic, Trigger_ID);
                at.requiredQuestHeroic = 0;
            }
        }

        MapEntry const* mapEntry = sMapStore.LookupEntry(at.target_mapId);
        if (!mapEntry)
        {
            sLog.outErrorDb("Table `areatrigger_teleport` has nonexistent target map (ID: %u) for Area trigger (ID:%u).", at.target_mapId, Trigger_ID);
            continue;
        }

        if (at.target_X == 0 && at.target_Y == 0 && at.target_Z == 0)
        {
            sLog.outErrorDb("Table `areatrigger_teleport` has area trigger (ID:%u) without target coordinates.", Trigger_ID);
            continue;
        }

        m_areaTriggers->SetTeleport(Trigger_ID, at);
    }

    sLog.outString(">> Loaded %u area trigger teleport definitions", count);
    sLog.outString();
}

/*
 * Searches for the areatrigger which teleports players out of the given map (only direct to continent)
 */
AreaTrigger const* ObjectMgr::GetGoBackTrigger(uint32 map_id) const
{
    const MapEntry* mapEntry = sMapStore.LookupEntry(map_id);
    if (!mapEntry || mapEntry->CorpseMapID < 0)
    {
        return NULL;
    }

    // Try to find one that teleports to the map we want to enter
    std::list<AreaTrigger const*> ghostTrigger;
    AreaTrigger const* compareTrigger = NULL;
    for (AreaTriggerStore::AreaTriggerMap::const_iterator itr = m_areaTriggers->Teleports().begin(); itr != m_areaTriggers->Teleports().end(); ++itr)
    {
        if (itr->second.target_mapId == uint32(mapEntry->CorpseMapID))
        {
            ghostTrigger.push_back(&itr->second);
            // First run, only consider AreaTrigger that teleport in the proper map
            if ((!compareTrigger || itr->second.IsLessOrEqualThan(compareTrigger)) && sAreaTriggerStore.LookupEntry(itr->first)->MapId == map_id)
            {
                if (itr->second.IsMinimal())
                {
                    return &itr->second;
                }

                compareTrigger = &itr->second;
            }
        }
    }
    if (compareTrigger)
    {
        return compareTrigger;
    }

    // Second attempt: take one fitting
    for (std::list<AreaTrigger const*>::const_iterator itr = ghostTrigger.begin(); itr != ghostTrigger.end(); ++itr)
    {
        if (!compareTrigger || (*itr)->IsLessOrEqualThan(compareTrigger))
        {
            if ((*itr)->IsMinimal())
            {
                return *itr;
            }

            compareTrigger = *itr;
        }
    }
    return compareTrigger;
}

/**
 * Searches for the areatrigger which teleports players to the given map
 */
AreaTrigger const* ObjectMgr::GetMapEntranceTrigger(uint32 Map) const
{
    AreaTrigger const* compareTrigger = NULL;
    MapEntry const* mEntry = sMapStore.LookupEntry(Map);

    for (AreaTriggerStore::AreaTriggerMap::const_iterator itr = m_areaTriggers->Teleports().begin(); itr != m_areaTriggers->Teleports().end(); ++itr)
    {
        if (itr->second.target_mapId == Map)
        {
            if (mEntry->Instanceable())
            {
                // Remark that IsLessOrEqualThan is no total order, and a->IsLeQ(b) != !b->IsLeQ(a)
                if (!compareTrigger || compareTrigger->IsLessOrEqualThan(&itr->second))
                {
                    compareTrigger = &itr->second;
                }
            }
            else
            {
                if (!compareTrigger || itr->second.IsLessOrEqualThan(compareTrigger))
                {
                    if (itr->second.IsMinimal())
                    {
                        return &itr->second;
                    }

                    compareTrigger = &itr->second;
                }
            }
        }
    }
    return compareTrigger;
}
