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
 * @file ObjectMgrQuestRelations.cpp
 * @brief ObjectMgr's creature and game object quest relation loaders and the quest game object loader.
 */

#include "ObjectMgr.h"
#include "LootStore.h"
#include "Database/DatabaseEnv.h"
#include "Log/Log.h"
#include "Utilities/ProgressBar.h"
#include "persistence/world/quests/QuestDataRepository.h"
#include "data/stores/GameObjectTemplateStore.h"

/**
 * @brief Loads quest relation mappings for a specific actor and role.
 *
 * @param map The destination relations map.
 * @param actor The quest actor type.
 * @param role The quest relation role.
 */
void ObjectMgr::LoadQuestRelationsHelper(QuestRelationsMap& map, QuestActor actor, QuestRole role)
{
    map.clear();                                            // need for reload case

    uint32 count = 0;

    std::vector<QuestRelationRow> rows = QuestDataRepository::QueryQuestRelations(actor, role);

    if (rows.empty())
    {
        BarGoLink bar(1);

        bar.step();

        sLog.outString();
        sLog.outErrorDb(">> Loaded 0 quest relations. DB table `quest_relations` is empty.");
        return;
    }

    BarGoLink bar(rows.size());

    for (QuestRelationRow const& row : rows)
    {
        bar.step();

        uint32 id    = row.entry;
        uint32 quest = row.quest;

        if (!m_quests->Find(quest))
        {
            sLog.outErrorDb("Table `quest_relations`: Quest %u listed for entry %u does not exist.", quest, id);
            continue;
        }

        map.insert(QuestRelationsMap::value_type(id, quest));

        ++count;
    }

    sLog.outString();
    sLog.outString(">> Loaded %u %s quest %s from `quest_relations`", count, (actor == 1) ? "gameobject" : "creature", (role == 1) ? "takers" : "givers");
}

/**
 * @brief Loads quest-giver relations for gameobjects.
 */
void ObjectMgr::LoadGameobjectQuestRelations()
{
    QuestRelationsMap& relations = m_questRelations->GameObjectStartsForEdit();
    LoadQuestRelationsHelper(relations, QA_GAMEOBJECT, QR_START);

    for (QuestRelationsMap::iterator itr = relations.begin(); itr != relations.end(); ++itr)
    {
        GameObjectInfo const* goInfo = GetGameObjectInfo(itr->first);
        if (!goInfo)
        {
            sLog.outErrorDb("Table `quest_relations` have data for nonexistent gameobject entry (%u) and existing quest %u", itr->first, itr->second);
        }
        else if (goInfo->type != GAMEOBJECT_TYPE_QUESTGIVER)
        {
            sLog.outErrorDb("Table `quest_relations` have data gameobject entry (%u) for quest %u, but GO is not GAMEOBJECT_TYPE_QUESTGIVER", itr->first, itr->second);
        }
    }
}

/**
 * @brief Loads quest-completion relations for gameobjects.
 */
void ObjectMgr::LoadGameobjectInvolvedRelations()
{
    QuestRelationsMap& relations = m_questRelations->GameObjectEndsForEdit();
    LoadQuestRelationsHelper(relations, QA_GAMEOBJECT, QR_END);

    for (QuestRelationsMap::iterator itr = relations.begin(); itr != relations.end(); ++itr)
    {
        GameObjectInfo const* goInfo = GetGameObjectInfo(itr->first);
        if (!goInfo)
        {
            sLog.outErrorDb("Table `quest_relations` have data for nonexistent gameobject entry (%u) and existing quest %u", itr->first, itr->second);
        }
        else if (goInfo->type != GAMEOBJECT_TYPE_QUESTGIVER)
        {
            sLog.outErrorDb("Table `quest_relations` have data gameobject entry (%u) for quest %u, but GO is not GAMEOBJECT_TYPE_QUESTGIVER", itr->first, itr->second);
        }
    }

    m_questRelations->RebuildQuestEnders();
}

/**
 * @brief Loads quest-giver relations for creatures.
 */
void ObjectMgr::LoadCreatureQuestRelations()
{
    QuestRelationsMap& relations = m_questRelations->CreatureStartsForEdit();
    LoadQuestRelationsHelper(relations, QA_CREATURE, QR_START);

    for (QuestRelationsMap::iterator itr = relations.begin(); itr != relations.end(); ++itr)
    {
        CreatureInfo const* cInfo = GetCreatureTemplate(itr->first);
        if (!cInfo)
        {
            sLog.outErrorDb("Table `quest_relations` have data for nonexistent creature entry (%u) and existing quest %u", itr->first, itr->second);
        }
        else if (!(cInfo->NpcFlags & UNIT_NPC_FLAG_QUESTGIVER))
        {
            sLog.outErrorDb("Table `quest_relations` has creature entry (%u) for quest %u, but npcflag does not include UNIT_NPC_FLAG_QUESTGIVER", itr->first, itr->second);
        }
    }
}

/**
 * @brief Loads quest-completion relations for creatures.
 */
void ObjectMgr::LoadCreatureInvolvedRelations()
{
    QuestRelationsMap& relations = m_questRelations->CreatureEndsForEdit();
    LoadQuestRelationsHelper(relations, QA_CREATURE, QR_END);

    for (QuestRelationsMap::iterator itr = relations.begin(); itr != relations.end(); ++itr)
    {
        CreatureInfo const* cInfo = GetCreatureTemplate(itr->first);
        if (!cInfo)
        {
            sLog.outErrorDb("Table `quest_relations` have data for nonexistent creature entry (%u) and existing quest %u", itr->first, itr->second);
        }
        else if (!(cInfo->NpcFlags & UNIT_NPC_FLAG_QUESTGIVER))
        {
            sLog.outErrorDb("Table `quest_relations` has creature entry (%u) for quest %u, but npcflag does not include UNIT_NPC_FLAG_QUESTGIVER", itr->first, itr->second);
        }
    }

    m_questRelations->RebuildQuestEnders();
}

/**
 * @brief Builds the set of gameobject entries that must activate for quests.
 */
void ObjectMgr::LoadGameObjectForQuests()
{
    m_questRelations->ClearGameObjectsForQuests();          // need for reload case

    if (!m_gameObjectTemplates->GetMaxEntry())
    {
        BarGoLink bar(1);
        bar.step();
        sLog.outString(">> Loaded 0 GameObjects for quests");
        sLog.outString();
        return;
    }

    BarGoLink bar(m_gameObjectTemplates->GetCount());
    uint32 count = 0;

    // collect GO entries for GO that must activated
    for (GameObjectTemplateStore::const_iterator itr = sObjectMgr.GetGameObjectTemplates().begin(); itr != sObjectMgr.GetGameObjectTemplates().end(); ++itr)
    {
        bar.step();
        switch (itr->type)
        {
            case GAMEOBJECT_TYPE_QUESTGIVER:
            {
                if (m_questRelations->GameObjectStartsOrEndsQuests(itr->id))
                {
                    m_questRelations->AddGameObjectForQuests(itr->id);
                    ++count;
                }

                break;
            }
            case GAMEOBJECT_TYPE_CHEST:
            {
                // scan GO chest with loot including quest items
                uint32 loot_id = itr->GetLootId();

                // always activate to quest, GO may not have loot, OR find if GO has loot for quest.
                if (itr->chest.questId || LootTemplates_Gameobject.HaveQuestLootFor(loot_id) ||
                    LootTemplates_Gameobject.HaveConditionalLootFor(loot_id))
                {
                    m_questRelations->AddGameObjectForQuests(itr->id);
                    ++count;
                }
                break;
            }
            case GAMEOBJECT_TYPE_GENERIC:
            {
                if (itr->_generic.questID)                  // quest related objects, has visual effects
                {
                    m_questRelations->AddGameObjectForQuests(itr->id);
                    ++count;
                }
                break;
            }
            case GAMEOBJECT_TYPE_SPELL_FOCUS:
            {
                if (itr->spellFocus.questID)                // quest related objects, has visual effect
                {
                    m_questRelations->AddGameObjectForQuests(itr->id);
                    ++count;
                }
                break;
            }
            case GAMEOBJECT_TYPE_GOOBER:
            {
                if (itr->goober.questId)                    // quests objects
                {
                    m_questRelations->AddGameObjectForQuests(itr->id);
                    ++count;
                }
                break;
            }
            default:
                break;
        }
    }

    sLog.outString(">> Loaded %u GameObjects for quests", count);
    sLog.outString();
}
