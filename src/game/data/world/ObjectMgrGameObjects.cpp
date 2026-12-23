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
 * @file ObjectMgrGameObjects.cpp
 * @brief ObjectMgr's game object spawn and addon loaders and the game object grid placement.
 */

#include <map>
#include "Utilities/PackedValues.h"
#include "ObjectMgr.h"
#include "Database/DatabaseEnv.h"
#include "Utilities/Singleton.h"
#include "Log/Log.h"
#include "Utilities/ProgressBar.h"
#include "data/dbc/DBCStores.h"
#include "data/records/MapGeometry.h"
#include "DisableMgr.h"
#include "persistence/world/spawns/GameObjectAddonRepository.h"
#include "persistence/world/spawns/SpawnRepository.h"
#include "data/stores/CellObjectGuidStore.h"
#include "data/stores/GameObjectTemplateStore.h"

/**
 * @brief Loads gameobject spawn records and validates their database data.
 */
void ObjectMgr::LoadGameObjects()
{
    std::vector<GameObjectSpawnDataRow> rows = SpawnRepository::QueryGameObjectSpawns();

    if (rows.empty())
    {
        BarGoLink bar(1);
        bar.step();
        sLog.outErrorDb(">> Loaded 0 gameobjects. DB table `gameobject` is empty.");
        sLog.outString();
        return;
    }

    // build single time for check spawnmask
    std::map<uint32, uint32> spawnMasks;
    for (uint32 i = 0; i < sMapStore.GetNumRows(); ++i)
        if (sMapStore.LookupEntry(i))
            for (int k = 0; k < MAX_DIFFICULTY; ++k)
                if (GetMapDifficultyData(i, Difficulty(k)))
                {
                    spawnMasks[i] |= (1 << k);
                }
    // Map 0 was removed from dbc as of 4.x.x
    spawnMasks[0] = 1 << REGULAR_DIFFICULTY;

    BarGoLink bar(rows.size());

    for (GameObjectSpawnDataRow const& row : rows)
    {
        bar.step();

        uint32 guid         = row.guid;
        uint32 entry        = row.id;

        if (DisableMgr::IsDisabledFor(DISABLE_TYPE_GAMEOBJECT_SPAWN, guid))
        {
            sLog.outDebug("Gameobject guid %u (entry %u) spawning is disabled.", guid, entry);
            continue;
        }

        GameObjectInfo const* gInfo = GetGameObjectInfo(entry);
        if (!gInfo)
        {
            sLog.outErrorDb("Table `gameobject` has gameobject (GUID: %u) with non existing gameobject entry %u, skipped.", guid, entry);
            continue;
        }

        if (!gInfo->displayId)
        {
            switch (gInfo->type)
            {
                    // can be invisible always and then not req. display id in like case
                case GAMEOBJECT_TYPE_TRAP:
                case GAMEOBJECT_TYPE_SPELL_FOCUS:
                    break;
                default:
                    sLog.outErrorDb("Gameobject (GUID: %u Entry %u GoType: %u) have displayId == 0 and then will always invisible in game.", guid, entry, gInfo->type);
                    break;
            }
        }
        else if (!sGameObjectDisplayInfoStore.LookupEntry(gInfo->displayId))
        {
            sLog.outErrorDb("Gameobject (GUID: %u Entry %u GoType: %u) have invalid displayId (%u), not loaded.", guid, entry, gInfo->type, gInfo->displayId);
            continue;
        }

        GameObjectData& data = m_gameObjectSpawns->FindOrAdd(guid);

        data.id             = entry;
        data.mapid          = row.map;
        data.posX           = row.positionX;
        data.posY           = row.positionY;
        data.posZ           = row.positionZ;
        data.orientation    = row.orientation;
        data.rotation.x     = row.rotation0;
        data.rotation.y     = row.rotation1;
        data.rotation.z     = row.rotation2;
        data.rotation.w     = row.rotation3;
        data.spawntimesecs  = row.spawntimesecs;
        data.animprogress   = row.animprogress;
        uint32 go_state     = row.state;
        data.spawnMask      = row.spawnMask;
        data.phaseMask      = row.phaseMask;
        int16 gameEvent     = row.gameEvent;
        int16 GuidPoolId    = row.guidPoolId;
        int16 EntryPoolId   = row.entryPoolId;

        MapEntry const* mapEntry = sMapStore.LookupEntry(data.mapid);
        if (!mapEntry)
        {
            sLog.outErrorDb("Table `gameobject` have gameobject (GUID: %u Entry: %u) that spawned at nonexistent map (Id: %u), skip", guid, data.id, data.mapid);
            continue;
        }

        if (data.spawnMask & ~spawnMasks[data.mapid])
            sLog.outErrorDb("Table `gameobject` have gameobject (GUID: %u Entry: %u) that have wrong spawn mask %u including not supported difficulty modes for map (Id: %u), skip", guid, data.id, data.spawnMask, data.mapid);

        if (data.spawntimesecs == 0 && gInfo->IsDespawnAtAction())
        {
            sLog.outErrorDb("Table `gameobject` have gameobject (GUID: %u Entry: %u) with `spawntimesecs` (0) value, but gameobejct marked as despawnable at action.", guid, data.id);
        }

        if (go_state >= MAX_GO_STATE)
        {
            sLog.outErrorDb("Table `gameobject` have gameobject (GUID: %u Entry: %u) with invalid `state` (%u) value, skip", guid, data.id, go_state);
            continue;
        }
        data.go_state       = GOState(go_state);

        if (data.rotation.x < -1.0f || data.rotation.x > 1.0f)
        {
            sLog.outErrorDb("Table `gameobject` have gameobject (GUID: %u Entry: %u) with invalid rotation.x (%f) value, skip", guid, data.id, data.rotation.x);
            continue;
        }

        if (data.rotation.y < -1.0f || data.rotation.y > 1.0f)
        {
            sLog.outErrorDb("Table `gameobject` have gameobject (GUID: %u Entry: %u) with invalid rotation.y (%f) value, skip", guid, data.id, data.rotation.y);
            continue;
        }

        if (data.rotation.z < -1.0f || data.rotation.z > 1.0f)
        {
            sLog.outErrorDb("Table `gameobject` have gameobject (GUID: %u Entry: %u) with invalid rotation.z (%f) value, skip", guid, data.id, data.rotation.z);
            continue;
        }

        if (data.rotation.w < -1.0f || data.rotation.w > 1.0f)
        {
            sLog.outErrorDb("Table `gameobject` have gameobject (GUID: %u Entry: %u) with invalid rotation.w (%f) value, skip", guid, data.id, data.rotation.w);
            continue;
        }

        if (!MaNGOS::IsValidMapPosition(data.mapid, data.posX, data.posY, data.posZ, data.orientation))
        {
            sLog.outErrorDb("Table `gameobject` have gameobject (GUID: %u Entry: %u) with invalid coordinates, skip", guid, data.id);
            continue;
        }

        if (data.phaseMask == 0)
        {
            sLog.outErrorDb("Table `gameobject` have gameobject (GUID: %u Entry: %u) with `phaseMask`=0 (not visible for anyone), set to 1.", guid, data.id);
            data.phaseMask = 1;
        }

        if (gameEvent == 0 && GuidPoolId == 0 && EntryPoolId == 0) // if not this is to be managed by GameEvent System or Pool system
        {
            AddGameobjectToGrid(guid, &data);
        }


        //uint32 zoneId, areaId;
        //sTerrainMgr.LoadTerrain(data.mapid)->GetZoneAndAreaId(zoneId, areaId, data.posX, data.posY, data.posZ);
        //sLog.outErrorDb("UPDATE gameobject SET zone_id=%u, area_id=%u WHERE guid=%u;", zoneId, areaId, guid);
    }

    sLog.outString();
    sLog.outString(">> Loaded %zu gameobjects", m_gameObjectSpawns->All().size());
}

void ObjectMgr::LoadGameObjectAddon()
{
    TableRead<GameObjectAddonRow> read = GameObjectAddonRepository::QueryGameObjectAddons();
    if (read.Unreadable())
    {
        sLog.outError("Error loading `gameobject_addon` table: %s\n", TableReadReason(read.status));
        Log::WaitBeforeContinueIfNeed();
        exit(1);
    }

    uint32 loaded = 0;
    if (read.status == TableReadStatus::Empty)
    {
        sLog.outError("gameobject_addon table is empty!\n");
    }
    else
    {
        m_gameObjectAddons->Clear();
        BarGoLink bar(read.rows.size());
        for (GameObjectAddonRow const& row : read.rows)
        {
            bar.step();
            GameObjectDataAddon addon;
            addon.guid = row.guid;
            addon.path_rotation = QuaternionData(row.pathRotation0, row.pathRotation1, row.pathRotation2, row.pathRotation3);
            m_gameObjectAddons->Set(row.guid, addon);
        }
        loaded = uint32(read.rows.size());
    }

    sLog.outString(">> Loaded %u gameobject addons", loaded);
    sLog.outString();

    for (uint32 i = 1; i < m_gameObjectAddons->GetMaxEntry(); ++i)
    {
        GameObjectDataAddon* addon = m_gameObjectAddons->FindForEdit(i);
        if (!addon)
        {
            continue;
        }

        if (!GetGODataPair(addon->guid))
        {
            sLog.outErrorDb("Gameobject (GUID: %u) does not exist but has a record in `gameobject_addon`", addon->guid);
            continue;
        }

        if (!addon->path_rotation.isUnit())
        {
            sLog.outErrorDb("Gameobject (GUID: %u) has invalid path rotation", addon->guid);
            addon->path_rotation = QuaternionData(0.f, 0.f, 0.f, 1.f);
        }
    }
}

/**
 * @brief Adds a gameobject spawn GUID to the grid lookup for its map cell.
 *
 * @param guid The gameobject spawn GUID.
 * @param data The gameobject spawn data.
 */
void ObjectMgr::AddGameobjectToGrid(uint32 guid, GameObjectData const* data)
{
    uint8 mask = data->spawnMask;
    for (uint8 i = 0; mask != 0; ++i, mask >>= 1)
    {
        if (mask & 1)
        {
            CellPair cell_pair = MaNGOS::ComputeCellPair(data->posX, data->posY);
            uint32 cell_id = (cell_pair.y_coord * TOTAL_NUMBER_OF_CELLS_PER_MAP) + cell_pair.x_coord;

            CellObjectGuids& cell_guids = m_cellObjectGuids->FindOrAddCell(data->mapid, i, cell_id);
            cell_guids.gameobjects.insert(guid);
        }
    }
}

/**
 * @brief Removes a gameobject spawn GUID from the grid lookup for its map cell.
 *
 * @param guid The gameobject spawn GUID.
 * @param data The gameobject spawn data.
 */
void ObjectMgr::RemoveGameobjectFromGrid(uint32 guid, GameObjectData const* data)
{
    uint8 mask = data->spawnMask;
    for (uint8 i = 0; mask != 0; ++i, mask >>= 1)
    {
        if (mask & 1)
        {
            CellPair cell_pair = MaNGOS::ComputeCellPair(data->posX, data->posY);
            uint32 cell_id = (cell_pair.y_coord * TOTAL_NUMBER_OF_CELLS_PER_MAP) + cell_pair.x_coord;

            CellObjectGuids& cell_guids = m_cellObjectGuids->FindOrAddCell(data->mapid, i, cell_id);
            cell_guids.gameobjects.erase(guid);
        }
    }
}
