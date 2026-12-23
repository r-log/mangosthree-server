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
 * @file ScriptMgr.cpp
 * @brief Script system manager implementation
 *
 * This file implements ScriptMgr which manages all game scripts:
 * - Creature AI scripts
 * - GameObject scripts
 * - Item scripts
 * - Area trigger scripts
 * - Spell scripts
 * - Quest scripts
 * - Instance scripts
 *
 * Scripts are loaded from script libraries and provide hooks for
 * customizing game behavior. The script manager routes events to
 * the appropriate script handlers.
 *
 * @see ScriptMgr for the manager class
 * @see ScriptedInstance for instance script base
 */

#include "Utilities/Errors.h"
#include <set>
#include "ScriptMgr.h"
#include "data/hooks/DbScriptHooks.h"
#include "Utilities/Singleton.h"
#include "Log/Log.h"
#include "Utilities/ProgressBar.h"
#include "data/world/ObjectMgr.h"
#include "data/world/WaypointManager.h"
#include <data/dbc/DBCStores.h>
#include "data/dbc/Path.h"
#include "maps/grid/GridNotifiers.h"
#include "maps/grid/GridNotifiersImpl.h"
#include "maps/grid/Cell.h"
#include "maps/grid/CellImpl.h"
#include "pvp/battleground/BattleGround.h"
#include "pvp/outdoor/OutdoorPvP.h"
#include "social/mail/Mail.h"
#include "maps/GridMap.h"

#include <cstring> /* std::strcmp */


ScriptMgr::ScriptMgr()
{
}

ScriptMgr::~ScriptMgr()
{
}

namespace
{
    /// The database script engine's answers to the domain: a scheduled step runs as a ScriptAction,
    /// and an event goes to the script library, a battleground or outdoor PvP zone, or the database
    /// event scripts.
    class DatabaseScriptHooks : public DbScriptHooks
    {
        public:
            bool RunStep(Map* map, DbScriptStep const& step) override
            {
                ScriptAction action(step.GetType(), map, step.GetSourceGuid(), step.GetTargetGuid(), step.GetOwnerGuid(), step.GetScript());
                return action.HandleScriptStep();
            }

            bool StartEvent(Map* map, uint32 id, Object* source, Object* target, bool isStart, Unit* forwardToPvp) override;
    };
}

DbScriptHooks& ScriptMgr::GetDbScriptHooks()
{
    static DatabaseScriptHooks hooks;
    return hooks;
}

/**
 * @brief Loads or reloads the named script library.
 *
 * @param libName The script library name.
 * @return ScriptLoadResult The library loading result.
 */
ScriptLoadResult ScriptMgr::LoadScriptLibrary(const char* libName)
{
    if (ScriptHooks::IsInstalled() && std::strcmp(libName, "mangosscript") == 0)
    {
        sScriptHooks.FreeScriptLibrary();
        sScriptHooks.InitScriptLibrary();
        return SCRIPT_LOAD_OK;
    }

    return SCRIPT_LOAD_ERR_NOT_FOUND;
}

/**
 * @brief Unloads the currently active script library.
 */
void ScriptMgr::UnloadScriptLibrary()
{
    sScriptHooks.FreeScriptLibrary();
}

/**
 * @brief Collects event ids that can legally start database event scripts.
 *
 * @param eventIds The set that receives discovered event ids.
 */
void ScriptMgr::CollectPossibleEventIds(std::set<uint32>& eventIds)
{
    // Load all possible script entries from gameobjects
    for (GameObjectTemplateStore::const_iterator itr = sObjectMgr.GetGameObjectTemplates().begin(); itr != sObjectMgr.GetGameObjectTemplates().end(); ++itr)
    {
        switch (itr->type)
        {
            case GAMEOBJECT_TYPE_GOOBER:
                eventIds.insert(itr->goober.eventId);
                break;
            case GAMEOBJECT_TYPE_CHEST:
                eventIds.insert(itr->chest.eventId);
                break;
            case GAMEOBJECT_TYPE_CAMERA:
                eventIds.insert(itr->camera.eventID);
                break;
            case GAMEOBJECT_TYPE_CAPTURE_POINT:
                eventIds.insert(itr->capturePoint.neutralEventID1);
                eventIds.insert(itr->capturePoint.neutralEventID2);
                eventIds.insert(itr->capturePoint.contestedEventID1);
                eventIds.insert(itr->capturePoint.contestedEventID2);
                eventIds.insert(itr->capturePoint.progressEventID1);
                eventIds.insert(itr->capturePoint.progressEventID2);
                eventIds.insert(itr->capturePoint.winEventID1);
                eventIds.insert(itr->capturePoint.winEventID2);
                break;
            case GAMEOBJECT_TYPE_DESTRUCTIBLE_BUILDING:
                eventIds.insert(itr->destructibleBuilding.damagedEvent);
                eventIds.insert(itr->destructibleBuilding.destroyedEvent);
                eventIds.insert(itr->destructibleBuilding.intactEvent);
                eventIds.insert(itr->destructibleBuilding.rebuildingEvent);
                break;
            default:
                break;
        }
    }

    // Load all possible script entries from spells
    for (uint32 i = 1; i < sSpellStore.GetNumRows(); ++i)
    {
        SpellEntry const* spell = sSpellStore.LookupEntry(i);
        if (spell)
        {
            for (int j = 0; j < MAX_EFFECT_INDEX; ++j)
            {
                SpellEffectEntry const* spellEffect = spell->GetSpellEffect(SpellEffectIndex(j));
                if (!spellEffect)
                {
                    continue;
                }

                if (spellEffect->Effect == SPELL_EFFECT_SEND_EVENT)
                {
                    if (spellEffect->EffectMiscValue_0)
                    {
                        eventIds.insert(spellEffect->EffectMiscValue_0);
                    }
                }
            }
        }
    }
    // Load all possible event entries from taxi path nodes
    for (size_t path_idx = 0; path_idx < sTaxiPathNodesByPath.size(); ++path_idx)
    {
        for (size_t node_idx = 0; node_idx < sTaxiPathNodesByPath[path_idx].size(); ++node_idx)
        {
            TaxiPathNodeEntry const& node = sTaxiPathNodesByPath[path_idx][node_idx];

            if (node.ArrivalEventID)
            {
                eventIds.insert(node.ArrivalEventID);
            }

            if (node.DepartureEventID)
            {
                eventIds.insert(node.DepartureEventID);
            }
        }
    }
}

/**
 * @brief Starts event `id`: the script library's hook first, then, for a game object's event with
 * `forwardToPvp` set, a battleground or an outdoor PvP zone (a player's own, or for another unit the
 * map's battleground or the zone the object stands in), and otherwise the database event scripts.
 *
 * @param map The map the event happens on.
 * @param id The event id.
 * @param source The object that sends the event.
 * @param target The event's target, or NULL.
 * @param isStart Whether the event starts (false: it ends).
 * @param forwardToPvp The unit that lets a battleground or an outdoor PvP zone take a game object's
 *                     event, or NULL.
 * @return true if a script, a zone or the database event scripts took the event.
 */
bool DatabaseScriptHooks::StartEvent(Map* map, uint32 id, Object* source, Object* target, bool isStart, Unit* forwardToPvp)
{
    MANGOS_ASSERT(source);

    // Handle SD3 script
    if (sScriptHooks.OnProcessEvent(id, source, target, isStart))
    {
        return true;
    }

    // Handle PvP Calls
    if (forwardToPvp && source->GetTypeId() == TYPEID_GAMEOBJECT)
    {
        BattleGround* bg = NULL;
        OutdoorPvP* opvp = NULL;
        if (Player* forwardToPvpPlayer = forwardToPvp->ToPlayer())
        {
            bg = forwardToPvpPlayer->GetBattleGround();
            if (!bg)
            {
                opvp = sOutdoorPvPMgr.GetScript(forwardToPvpPlayer->GetCachedZoneId());
            }
        }
        else
        {
            if (map->IsBattleGroundOrArena())
            {
                bg = ((BattleGroundMap*)map)->GetBG();
            }
            else                                            // Use the go, because GOs don't move
            {
                GameObject const* go = static_cast<GameObject*>(source);
                opvp = sOutdoorPvPMgr.GetScript(go->GetTerrain()->GetZoneId(
                           go->Where().X(), go->Where().Y(), go->Where().Z()));
            }
        }

        if (bg && bg->HandleEvent(id, static_cast<GameObject*>(source)))
        {
            return true;
        }

        if (opvp && opvp->HandleEvent(id, static_cast<GameObject*>(source)))
        {
            return true;
        }
    }

    Map::ScriptExecutionParam execParam = Map::SCRIPT_EXEC_PARAM_UNIQUE_BY_SOURCE_TARGET;
    if (source->isType(TYPEMASK_CREATURE_OR_GAMEOBJECT))
    {
        execParam = Map::SCRIPT_EXEC_PARAM_UNIQUE_BY_SOURCE;
    }
    else if (target && target->isType(TYPEMASK_CREATURE_OR_GAMEOBJECT))
    {
        execParam = Map::SCRIPT_EXEC_PARAM_UNIQUE_BY_TARGET;
    }

    return map->ScriptsStart(DBS_ON_EVENT, id, source, target, execParam);
}

// Wrappers
/**
 * @brief Sets the external waypoint table used by the waypoint manager.
 *
 * @param tableName The external waypoint table name.
 */
void SetExternalWaypointTable(char const* tableName)
{
    sWaypointMgr.SetExternalWPTable(tableName);
}

/**
 * @brief Adds a waypoint node from an external waypoint table.
 *
 * @param entry The creature entry owning the path.
 * @param pathId The path identifier.
 * @param pointId The waypoint point identifier.
 * @param x The waypoint X coordinate.
 * @param y The waypoint Y coordinate.
 * @param z The waypoint Z coordinate.
 * @param o The waypoint orientation.
 * @param waittime The wait time at the node.
 * @return true if the waypoint was added; otherwise false.
 */
bool AddWaypointFromExternal(uint32 entry, int32 pathId, uint32 pointId, float x, float y, float z, float o, uint32 waittime)
{
    return sWaypointMgr.AddExternalNode(entry, pathId, pointId, x, y, z, o, waittime);
}
