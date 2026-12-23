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
 * @file ObjectMgrGossipMenu.cpp
 * @brief ObjectMgr's gossip menu and gossip menu item loaders and their checks.
 */

#include <map>
#include <set>
#include "ObjectMgr.h"
#include "Database/DatabaseEnv.h"
#include "Utilities/Singleton.h"
#include "Log/Log.h"
#include "Utilities/ProgressBar.h"
#include "data/stores/DbScriptStore.h"
#include "data/records/GossipRecords.h"
#include "persistence/world/npcs/NpcDataRepository.h"
#include "data/stores/GameObjectTemplateStore.h"

/**
 * @brief Loads gossip menu headers and validates linked texts, scripts, and conditions.
 *
 * @param gossipScriptSet The set of known gossip scripts to mark as used.
 */
void ObjectMgr::LoadGossipMenu(std::set<uint32>& gossipScriptSet)
{
    m_gossipMenus->ClearMenus();
    std::vector<GossipMenuRow> rows = NpcDataRepository::QueryGossipMenus();

    if (rows.empty())
    {
        BarGoLink bar(1);
        bar.step();
        sLog.outErrorDb(">> Loaded gossip_menu, table is empty!");
        sLog.outString();
        return;
    }

    BarGoLink bar(rows.size());

    uint32 count = 0;

    for (GossipMenuRow const& row : rows)
    {
        bar.step();

        GossipMenus gMenu;

        gMenu.entry             = row.entry;
        gMenu.text_id           = row.textId;
        gMenu.script_id         = row.scriptId;

        gMenu.conditionId       = row.conditionId;

        if (!GetGossipText(gMenu.text_id))
        {
            sLog.outErrorDb("Table gossip_menu entry %u are using non-existing text_id %u", gMenu.entry, gMenu.text_id);
            continue;
        }

        // Check script-id
        if (gMenu.script_id)
        {
            ScriptChainMap const* scm = sDbScriptStore.GetScriptChainMap(DBS_ON_GOSSIP);
            if (!scm)
            {
                continue;
            }

            if (scm->find(gMenu.script_id) == scm->end())
            {
                sLog.outErrorDb("Table gossip_menu for menu %u, text-id %u have script_id %u that does not exist in `db_scripts [type = %d]`, ignoring", gMenu.entry, gMenu.text_id, gMenu.script_id, DBS_ON_GOSSIP);
                continue;
            }

            // Remove used script id
            gossipScriptSet.erase(gMenu.script_id);
        }

        if (gMenu.conditionId)
        {
            const PlayerCondition* condition = sObjectMgr.GetCondition(gMenu.conditionId);
            if (!condition)
            {
                sLog.outErrorDb("Table gossip_menu for menu %u, text-id %u has condition_id %u that does not exist in `conditions`, ignoring", gMenu.entry, gMenu.text_id, gMenu.conditionId);
                gMenu.conditionId = 0;
            }
        }

        m_gossipMenus->AddMenu(gMenu);

        ++count;
    }

    // post loading tests
    for (uint32 i = 1; i < sObjectMgr.GetCreatureTemplates().GetMaxEntry(); ++i)
    {
        if (CreatureInfo const* cInfo = ObjectMgr::GetCreatureTemplate(i))
        {
            if (cInfo->GossipMenuId)
            {
                if (!m_gossipMenus->HasMenu(cInfo->GossipMenuId))
                {
                    sLog.outErrorDb("Creature (Entry: %u) has GossipMenuId = %u for nonexistent menu", cInfo->Entry, cInfo->GossipMenuId);
                }
            }
        }
    }

    if (!sLog.HasLogFilter(LOG_FILTER_DB_STRICTED_CHECK))
    {
        for (GameObjectTemplateStore::const_iterator itr = sObjectMgr.GetGameObjectTemplates().begin(); itr != sObjectMgr.GetGameObjectTemplates().end(); ++itr)
        {
            if (uint32 menuid = itr->GetGossipMenuId())
            {
                if (!m_gossipMenus->HasMenu(menuid))
                {
                    sLog.outErrorDb("Gameobject (Entry: %u) has gossip_menu_id = %u for nonexistent menu", itr->id, menuid);
                }
            }
        }
    }

    sLog.outString(">> Loaded %u gossip_menu entries", count);
    sLog.outString();
}

/**
 * @brief Loads gossip menu options and validates linked menus, scripts, POIs, and conditions.
 *
 * @param gossipScriptSet The set of known gossip scripts to mark as used.
 */
void ObjectMgr::LoadGossipMenuItems(std::set<uint32>& gossipScriptSet)
{
    m_gossipMenus->ClearMenuItems();

    std::vector<GossipMenuOptionRow> rows = NpcDataRepository::QueryGossipMenuOptions();

    if (rows.empty())
    {
        BarGoLink bar(1);
        bar.step();
        sLog.outErrorDb(">> Loaded gossip_menu_option, table is empty!");
        sLog.outString();
        return;
    }

    // prepare data for unused menu ids
    std::set<uint32> menu_ids;                              // for later integrity check
    if (!sLog.HasLogFilter(LOG_FILTER_DB_STRICTED_CHECK))   // check unused menu ids only in strict mode
    {
        for (GossipMenusMap::const_iterator itr = m_gossipMenus->AllMenus().begin(); itr != m_gossipMenus->AllMenus().end(); ++itr)
            if (itr->first)
            {
                menu_ids.insert(itr->first);
            }

        for (GameObjectTemplateStore::const_iterator itr = sObjectMgr.GetGameObjectTemplates().begin(); itr != sObjectMgr.GetGameObjectTemplates().end(); ++itr)
            if (uint32 menuid = itr->GetGossipMenuId())
            {
                menu_ids.erase(menuid);
            }
    }

    // loading
    BarGoLink bar(rows.size());

    uint32 count = 0;

    // prepare menuid -> CreatureInfo map for fast access
    typedef  std::multimap<uint32, const CreatureInfo*> Menu2CInfoMap;
    Menu2CInfoMap menu2CInfoMap;
    for (uint32 i = 1;  i < sObjectMgr.GetCreatureTemplates().GetMaxEntry(); ++i)
        if (CreatureInfo const* cInfo = ObjectMgr::GetCreatureTemplate(i))
            if (cInfo->GossipMenuId)
            {
                menu2CInfoMap.insert(Menu2CInfoMap::value_type(cInfo->GossipMenuId, cInfo));

                // unused check data preparing part
                if (!sLog.HasLogFilter(LOG_FILTER_DB_STRICTED_CHECK))
                {
                    menu_ids.erase(cInfo->GossipMenuId);
                }
            }

    for (GossipMenuOptionRow const& row : rows)
    {
        bar.step();

        GossipMenuItems gMenuItem;

        gMenuItem.menu_id               = row.menuId;
        gMenuItem.id                    = row.id;
        gMenuItem.option_icon           = row.optionIcon;
        gMenuItem.option_text           = row.optionText;
        gMenuItem.option_id             = row.optionId;
        gMenuItem.npc_option_npcflag    = row.npcOptionNpcflag;
        gMenuItem.action_menu_id        = row.actionMenuId;
        gMenuItem.action_poi_id         = row.actionPoiId;
        gMenuItem.action_script_id      = row.actionScriptId;
        gMenuItem.action_trainer_id     = row.actionTrainerId;
        gMenuItem.box_coded             = row.boxCoded != 0;
        gMenuItem.box_money             = row.boxMoney;
        gMenuItem.box_text              = row.boxText;

        gMenuItem.conditionId           = row.conditionId;

        if (gMenuItem.menu_id)                              // == 0 id is special and not have menu_id data
        {
            if (!m_gossipMenus->HasMenu(gMenuItem.menu_id))
            {
                sLog.outErrorDb("Gossip menu option (MenuId: %u) for nonexistent menu", gMenuItem.menu_id);
                continue;
            }
        }

        if (gMenuItem.action_menu_id > 0)
        {
            if (!m_gossipMenus->HasMenu(gMenuItem.action_menu_id))
            {
                sLog.outErrorDb("Gossip menu option (MenuId: %u Id: %u) have action_menu_id = %u for nonexistent menu", gMenuItem.menu_id, gMenuItem.id, gMenuItem.action_menu_id);
            }
            else if (!sLog.HasLogFilter(LOG_FILTER_DB_STRICTED_CHECK))
            {
                menu_ids.erase(gMenuItem.action_menu_id);
            }
        }

        if (gMenuItem.option_icon >= GOSSIP_ICON_MAX)
        {
            sLog.outErrorDb("Table gossip_menu_option for menu %u, id %u has unknown icon id %u. Replacing with GOSSIP_ICON_CHAT", gMenuItem.menu_id, gMenuItem.id, gMenuItem.option_icon);
            gMenuItem.option_icon = GOSSIP_ICON_CHAT;
        }

        if (gMenuItem.option_id == GOSSIP_OPTION_NONE)
        {
            sLog.outErrorDb("Table gossip_menu_option for menu %u, id %u use option id GOSSIP_OPTION_NONE. Option will never be used", gMenuItem.menu_id, gMenuItem.id);
        }

        if (gMenuItem.option_id >= GOSSIP_OPTION_MAX)
        {
            sLog.outErrorDb("Table gossip_menu_option for menu %u, id %u has unknown option id %u. Option will not be used", gMenuItem.menu_id, gMenuItem.id, gMenuItem.option_id);
        }

        if (gMenuItem.menu_id && gMenuItem.npc_option_npcflag)
        {
            bool found_menu_uses = false;
            bool found_flags_uses = false;

            std::pair<Menu2CInfoMap::const_iterator, Menu2CInfoMap::const_iterator> tm_bounds = menu2CInfoMap.equal_range(gMenuItem.menu_id);
            for (Menu2CInfoMap::const_iterator it2 = tm_bounds.first; !found_flags_uses && it2 != tm_bounds.second; ++it2)
            {
                CreatureInfo const* cInfo = it2->second;

                found_menu_uses = true;

                // some from creatures with gossip menu can use gossip option base at npc_flags
                if (gMenuItem.npc_option_npcflag & cInfo->NpcFlags)
                {
                    found_flags_uses = true;
                }
            }

            if (found_menu_uses && !found_flags_uses)
            {
                sLog.outErrorDb("Table gossip_menu_option for menu %u, id %u has `npc_option_npcflag` = %u but creatures using this menu does not have corresponding `NpcFlags`. Option will not accessible in game.", gMenuItem.menu_id, gMenuItem.id, gMenuItem.npc_option_npcflag);
            }
        }

        if (gMenuItem.action_poi_id && !GetPointOfInterest(gMenuItem.action_poi_id))
        {
            sLog.outErrorDb("Table gossip_menu_option for menu %u, id %u use non-existing action_poi_id %u, ignoring", gMenuItem.menu_id, gMenuItem.id, gMenuItem.action_poi_id);
            gMenuItem.action_poi_id = 0;
        }

        if (gMenuItem.action_trainer_id && gMenuItem.option_id != GOSSIP_OPTION_TRAINER)
        {
            sLog.outErrorDb("Table gossip_menu_option for menu %u, id %u has action_trainer_id %u but is not a trainer option, ignoring", gMenuItem.menu_id, gMenuItem.id, gMenuItem.action_trainer_id);
            gMenuItem.action_trainer_id = 0;
        }

        if (gMenuItem.action_script_id)
        {
            ScriptChainMap const* scm = sDbScriptStore.GetScriptChainMap(DBS_ON_GOSSIP);
            if (!scm)
            {
                continue;
            }

            if (scm->find(gMenuItem.action_script_id) == scm->end())
            {
                sLog.outErrorDb("Table gossip_menu_option for menu %u, id %u have action_script_id %u that does not exist in `db_scripts [type = %d]`, ignoring", gMenuItem.menu_id, gMenuItem.id, gMenuItem.action_script_id, DBS_ON_GOSSIP);
                continue;
            }

            // Remove used script id
            gossipScriptSet.erase(gMenuItem.action_script_id);
        }

        if (gMenuItem.conditionId)
        {
            const PlayerCondition* condition = sObjectMgr.GetCondition(gMenuItem.conditionId);
            if (!condition)
            {
                sLog.outErrorDb("Table gossip_menu_option for menu %u, id %u has condition_id %u that does not exist in `conditions`, ignoring", gMenuItem.menu_id, gMenuItem.id, gMenuItem.conditionId);
                gMenuItem.conditionId = 0;
            }
        }

        m_gossipMenus->AddMenuItem(gMenuItem);

        ++count;
    }

    if (!sLog.HasLogFilter(LOG_FILTER_DB_STRICTED_CHECK))
    {
        for (std::set<uint32>::const_iterator itr = menu_ids.begin(); itr != menu_ids.end(); ++itr)
        {
            sLog.outErrorDb("Table `gossip_menu` contain unused (in creature or GO or menu options) menu id %u.", *itr);
        }
    }

    sLog.outString(">> Loaded %u gossip_menu_option entries", count);
    sLog.outString();
}

/**
 * @brief Reloads gossip menus, gossip options, and their core-side caches.
 */
void ObjectMgr::LoadGossipMenus()
{
    ScriptChainMap const* scm = sDbScriptStore.GetScriptChainMap(DBS_ON_GOSSIP);
    if (!scm)
    {
        return;
    }

    // Check which script-ids in db_scripts type DBS_ON_GOSSIP are not used
    std::set<uint32> gossipScriptSet;
    for (ScriptChainMap::const_iterator itr = scm->begin(); itr != scm->end(); ++itr)
    {
        gossipScriptSet.insert(itr->first);
    }

    // Load gossip_menu and gossip_menu_option data
    sLog.outString("(Re)Loading Gossip menus...");
    LoadGossipMenu(gossipScriptSet);
    sLog.outString("(Re)Loading Gossip menu options...");
    LoadGossipMenuItems(gossipScriptSet);

    for (std::set<uint32>::const_iterator itr = gossipScriptSet.begin(); itr != gossipScriptSet.end(); ++itr)
    {
        sLog.outErrorDb("Table `db_scripts [type = %d]` contains unused script, id %u.", DBS_ON_GOSSIP, *itr);
    }
}
