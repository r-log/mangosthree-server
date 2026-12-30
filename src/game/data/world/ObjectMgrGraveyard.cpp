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
 * @file ObjectMgrGraveyard.cpp
 * @brief ObjectMgr's graveyard zones: the loader, the closest-graveyard query and the graveyard link lookups and edits.
 */

#include "ObjectMgr.h"
#include "data/hooks/TerrainFacts.h"
#include "data/dbc/DBCStores.h"
#include "Database/DatabaseEnv.h"
#include "Utilities/Singleton.h"

#include "Log/Log.h"
#include "Utilities/ObjectGuid.h"
#include "data/hooks/WorldBroadcast.h"
#include "Utilities/ProgressBar.h"
#include "data/records/Language.h"
#include "PoolManager.h"
#include "GameEventMgr.h"
#include "Utilities/Util.h"
#include "WaypointManager.h"
#include "data/dbc/DB2Structure.h"
#include "data/dbc/DB2Stores.h"
#include "DisableMgr.h"

#include <limits>
#include <utility>
#include "persistence/world/maps/MapDataRepository.h"
#include "data/stores/GraveyardStore.h"
#include "data/world/Cemeteries.h"

/**
 * @brief Loads graveyard to zone links from the database.
 */
void ObjectMgr::LoadGraveyardZones()
{
    m_graveyards->Clear();                                   // need for reload case

    std::vector<GraveyardZoneRow> rows = MapDataRepository::QueryGraveyardZones();

    uint32 count = 0;

    if (rows.empty())
    {
        BarGoLink bar(1);
        bar.step();
        sLog.outString(">> Loaded %u graveyard-zone links", count);
        sLog.outString();
        return;
    }

    BarGoLink bar(rows.size());

    for (GraveyardZoneRow const& row : rows)
    {
        ++count;
        bar.step();

        uint32 safeLocId = row.id;
        uint32 zoneId = row.ghostZone;
        uint32 team   = row.faction;

        WorldSafeLocsEntry const* entry = sWorldSafeLocsStore.LookupEntry(safeLocId);
        if (!entry)
        {
            sLog.outErrorDb("Table `game_graveyard_zone` has record for not existing graveyard (WorldSafeLocs.dbc id) %u, skipped.", safeLocId);
            continue;
        }

        AreaTableEntry const* areaEntry = GetAreaEntryByAreaID(zoneId);
        if (!areaEntry)
        {
            sLog.outErrorDb("Table `game_graveyard_zone` has record for not existing zone id (%u), skipped.", zoneId);
            continue;
        }

        if (areaEntry->ParentAreaID != 0)
        {
            sLog.outErrorDb("Table `game_graveyard_zone` has record subzone id (%u) instead of zone, skipped.", zoneId);
            continue;
        }

        if (team != TEAM_BOTH_ALLOWED && team != HORDE && team != ALLIANCE)
        {
            sLog.outErrorDb("Table `game_graveyard_zone` has record for non player faction (%u), skipped.", team);
            continue;
        }

        if (!AddGraveYardLink(safeLocId, zoneId, Team(team), false))
        {
            sLog.outErrorDb("Table `game_graveyard_zone` has a duplicate record for Graveyard (ID: %u) and Zone (ID: %u), skipped.", safeLocId, zoneId);
        }
    }

    sLog.outString(">> Loaded %u graveyard-zone links", count);
    sLog.outString();
}

/**
 * @brief Gets the zone that graveyards are linked to for a zone id.
 *
 * Links name top-level zones only (LoadGraveyardZones skips any other area), but GetZoneId() gives an
 * area's direct parent. Where zones nest (Vashj'ir, Stranglethorn Vale) that parent is itself inside a
 * zone and has no link of its own.
 *
 * @param zoneId The zone id, as GetZoneId() returns it.
 * @return The top-level zone id, or zoneId if AreaTable.dbc has no such area.
 */
uint32 Cemeteries::LinkZone(uint32 zoneId)
{
    // AreaTable.dbc chains are at most three areas long; the bound only guards a broken table
    AreaTableEntry const* area = GetAreaEntryByAreaID(zoneId);
    for (int depth = 0; area && area->ParentAreaID && depth < 8; ++depth)
    {
        zoneId = area->ParentAreaID;
        area = GetAreaEntryByAreaID(zoneId);
    }
    return zoneId;
}

/**
 * @brief Gets the closest suitable graveyard for a location and faction.
 *
 * @param x The world x coordinate.
 * @param y The world y coordinate.
 * @param z The world z coordinate.
 * @param MapId The map id.
 * @param team The player's faction.
 * @return The closest matching graveyard safe location, or null if none is linked.
 */
WorldSafeLocsEntry const* ObjectMgr::GetClosestGraveYard(float x, float y, float z, uint32 MapId, Team team)
{
    // search for zone associated closest graveyard
    uint32 zoneId = Cemeteries::LinkZone(sTerrainFacts.ZoneId(MapId, x, y, z));

    // Simulate std. algorithm:
    //   found some graveyard associated to (ghost_zone,ghost_map)
    //
    //   if mapId == graveyard.mapId (ghost in plain zone or city or battleground) and search graveyard at same map
    //     then check faction
    //   if mapId != graveyard.mapId (ghost in instance) and search any graveyard associated
    //     then check faction
    GraveYardMapBounds bounds = m_graveyards->Zone(zoneId);

    if (bounds.first == bounds.second)
    {
        sLog.outErrorDb("Table `game_graveyard_zone` incomplete: Zone %u Team %u does not have a linked graveyard.", zoneId, uint32(team));
        return NULL;
    }

    // at corpse map
    bool foundNear = false;
    float distNear;
    WorldSafeLocsEntry const* entryNear = NULL;

    // at entrance map for corpse map
    bool foundEntr = false;
    float distEntr;
    WorldSafeLocsEntry const* entryEntr = NULL;

    // some where other
    WorldSafeLocsEntry const* entryFar = NULL;

    MapEntry const* mapEntry = sMapStore.LookupEntry(MapId);

    for (GraveYardMap::const_iterator itr = bounds.first; itr != bounds.second; ++itr)
    {
        GraveYardData const& data = itr->second;

        // Checked on load
        WorldSafeLocsEntry const* entry = sWorldSafeLocsStore.LookupEntry(data.safeLocId);

        // skip enemy faction graveyard
        // team == TEAM_BOTH_ALLOWED case can be at call from .neargrave
        // TEAM_INVALID != team for all teams
        if (data.team != TEAM_BOTH_ALLOWED && data.team != team && team != TEAM_BOTH_ALLOWED)
        {
            continue;
        }

        // find now nearest graveyard at other (continent) map
        if (MapId != entry->Continent)
        {
            // if find graveyard at different map from where entrance placed (or no entrance data), use any first
            if (!mapEntry ||
                    mapEntry->CorpseMapID < 0 ||
                    uint32(mapEntry->CorpseMapID) != entry->Continent ||
                    (mapEntry->Corpse_0 == 0 && mapEntry->Corpse_1 == 0))
            {
                // not have any coordinates for check distance anyway
                entryFar = entry;
                continue;
            }

            // at entrance map calculate distance (2D);
            float dist2 = (entry->Loc_0 - mapEntry->Corpse_0) * (entry->Loc_0 - mapEntry->Corpse_0)
                          + (entry->Loc_1 - mapEntry->Corpse_1) * (entry->Loc_1 - mapEntry->Corpse_1);
            if (foundEntr)
            {
                if (dist2 < distEntr)
                {
                    distEntr = dist2;
                    entryEntr = entry;
                }
            }
            else
            {
                foundEntr = true;
                distEntr = dist2;
                entryEntr = entry;
            }
        }
        // find now nearest graveyard at same map
        else
        {
            float dist2 = (entry->Loc_0 - x) * (entry->Loc_0 - x) + (entry->Loc_1 - y) * (entry->Loc_1 - y) + (entry->Loc_2 - z) * (entry->Loc_2 - z);
            if (foundNear)
            {
                if (dist2 < distNear)
                {
                    distNear = dist2;
                    entryNear = entry;
                }
            }
            else
            {
                foundNear = true;
                distNear = dist2;
                entryNear = entry;
            }
        }
    }

    if (entryNear)
    {
        return entryNear;
    }

    if (entryEntr)
    {
        return entryEntr;
    }

    return entryFar;
}

/**
 * @brief Finds graveyard link data for a graveyard id and zone.
 *
 * @param id The graveyard safe location id.
 * @param zoneId The zone id.
 * @return The graveyard link data, or null if not found.
 */
GraveYardData const* ObjectMgr::FindGraveYardData(uint32 id, uint32 zoneId) const
{
    return m_graveyards->Find(id, zoneId);
}

/**
 * @brief Adds a graveyard link for a zone and optional database persistence.
 *
 * @param id The graveyard safe location id.
 * @param zoneId The zone id.
 * @param team The faction restriction for the link.
 * @param inDB true to also insert the link into the database.
 * @return true if the link was added; otherwise, false.
 */
bool ObjectMgr::AddGraveYardLink(uint32 id, uint32 zoneId, Team team, bool inDB)
{
    if (FindGraveYardData(id, zoneId))                      // This ensures that (safeLoc)Id,  zoneId is unique in the store
    {
        return false;
    }

    // add link to loaded data
    GraveYardData data;
    data.safeLocId = id;
    data.team = team;

    m_graveyards->Add(zoneId, data);

    // add link to DB
    if (inDB)
    {
        MapDataRepository::InsertGraveyardZone(id, zoneId, uint32(team));
    }

    return true;
}

/**
 * @brief Updates the faction restriction for an existing graveyard link.
 *
 * @param id The graveyard safe location id.
 * @param zoneId The zone id.
 * @param team The faction restriction to set.
 */
void ObjectMgr::SetGraveYardLinkTeam(uint32 id, uint32 zoneId, Team team)
{
    if (GraveYardData* data = m_graveyards->FindForEdit(id, zoneId))
    {
        data->team = team;                                  // Validate link
        return;
    }

    if (team == TEAM_INVALID)
    {
        return;
    }

    AfterMapPhasePost const post = { AfterMapPhasePost::GRAVEYARD_LINK_TEAM, zoneId, 0, team, id };
    if (sWorldBroadcast.PostAfterMapPhase(post))
    {
        return;
    }

    // Link expected but not exist.
    sLog.outErrorDb("ObjectMgr::SetGraveYardLinkTeam called for safeLoc %u, zoneId %u, but no graveyard link for this found in database.", id, zoneId);
    AddGraveYardLink(id, zoneId, team);                     // Add to prevent further error message and correct mechanismn
}

bool Cemeteries::Serves(uint32 safeLocId, uint32 zoneId, Team team)
{
    GraveYardData const* link = sObjectMgr.FindGraveYardData(safeLocId, LinkZone(zoneId));
    return link && (link->team == TEAM_BOTH_ALLOWED || link->team == team);
}

std::vector<uint32> Cemeteries::OfZone(uint32 zoneId, Team team, uint32 idBound)
{
    std::vector<uint32> cemeteries;
    for (uint32 id = 1; id < idBound; ++id)
    {
        if (Serves(id, zoneId, team))
        {
            cemeteries.push_back(id);
        }
    }
    return cemeteries;
}

WorldSafeLocsEntry const* Cemeteries::Choose(WorldSafeLocsEntry const* closest,
                                             std::pair<uint32, uint32> const& preferred, uint32 lowGuid,
                                             uint32 zoneId, Team team)
{
    if (preferred.first != lowGuid || !Serves(preferred.second, zoneId, team))
    {
        return closest;
    }
    WorldSafeLocsEntry const* chosen = sWorldSafeLocsStore.LookupEntry(preferred.second);
    return chosen ? chosen : closest;
}
