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
 * @file ObjectMgrTrainerVendor.cpp
 * @brief ObjectMgr's trainer and vendor list loaders, from the direct tables and from templates.
 */

#include <set>
#include "ObjectMgr.h"
#include "Database/DatabaseEnv.h"
#include "Utilities/Singleton.h"
#include "Log/Log.h"
#include "Utilities/ProgressBar.h"
#include "data/dbc/DBCStores.h"
#include "spells/data/SpellMgr.h"
#include "persistence/world/npcs/NpcDataRepository.h"
#include "data/stores/TrainerSpellStore.h"
#include "data/stores/VendorItemStore.h"

/**
 * @brief Loads trainer spell data from a database table.
 *
 * @param tableName The source table name.
 * @param isTemplates true when loading trainer templates instead of direct trainer entries.
 */
void ObjectMgr::LoadTrainers(char const* tableName, bool isTemplates)
{
    m_trainerSpells->Clear(isTemplates);                     // For reload case

    std::set<uint32> skip_trainers;

    std::vector<TrainerSpellRow> rows = NpcDataRepository::QueryTrainerSpells(tableName);

    if (rows.empty())
    {
        BarGoLink bar(1);
        bar.step();
        sLog.outString(">> Loaded `%s`, table is empty!", tableName);
        sLog.outString();
        return;
    }

    BarGoLink bar(rows.size());

    std::set<uint32> talentIds;

    uint32 count = 0;
    for (TrainerSpellRow const& row : rows)
    {
        bar.step();

        uint32 entry  = row.entry;
        uint32 spell  = row.spell;

        SpellEntry const* spellinfo = sSpellStore.LookupEntry(spell);
        if (!spellinfo)
        {
            sLog.outErrorDb("Table `%s` (Entry: %u ) has non existing spell %u, ignore", tableName, entry, spell);
            continue;
        }

        if (!SpellMgr::IsSpellValid(spellinfo))
        {
            sLog.outErrorDb("Table `%s` (Entry: %u) has broken learning spell %u, ignore", tableName, entry, spell);
            continue;
        }

        if (GetTalentSpellCost(spell))
        {
            if (talentIds.find(spell) == talentIds.end())
            {
                sLog.outErrorDb("Table `%s` has talent as learning spell %u, ignore", tableName, spell);
                talentIds.insert(spell);
            }
            continue;
        }

        if (!isTemplates)
        {
            CreatureInfo const* cInfo = GetCreatureTemplate(entry);

            if (!cInfo)
            {
                sLog.outErrorDb("Table `%s` have entry for nonexistent creature template (Entry: %u), ignore", tableName, entry);
                continue;
            }

            if (!(cInfo->NpcFlags & UNIT_NPC_FLAG_TRAINER))
            {
                if (skip_trainers.find(entry) == skip_trainers.end())
                {
                    sLog.outErrorDb("Table `%s` have data for creature (Entry: %u) without trainer flag, ignore", tableName, entry);
                    skip_trainers.insert(entry);
                }
                continue;
            }

            if (TrainerSpellData const* tSpells = cInfo->TrainerTemplateId ? GetNpcTrainerTemplateSpells(cInfo->TrainerTemplateId) : NULL)
            {
                if (tSpells->spellList.find(spell) != tSpells->spellList.end())
                {
                    sLog.outErrorDb("Table `%s` (Entry: %u) has spell %u listed in trainer template %u, ignore", tableName, entry, spell, cInfo->TrainerTemplateId);
                    continue;
                }
            }
        }

        TrainerSpellData& data = m_trainerSpells->FindOrAdd(isTemplates, entry);

        TrainerSpell& trainerSpell = data.spellList[spell];
        trainerSpell.spell         = spell;
        trainerSpell.spellCost     = row.spellcost;
        trainerSpell.reqSkill      = row.reqskill;
        trainerSpell.reqSkillValue = row.reqskillvalue;
        trainerSpell.reqLevel      = row.reqlevel;

        uint32 const reqAbilities[MAX_TRAINER_REQ_ABILITIES] = { row.reqability1, row.reqability2, row.reqability3 };
        for (int i = 0; i < MAX_TRAINER_REQ_ABILITIES; ++i)
        {
            if (reqAbilities[i] && !sSpellStore.LookupEntry(reqAbilities[i]))
            {
                sLog.outErrorDb("Table `%s` (Entry: %u) has non existing required ability %u for spell %u, ignore", tableName, entry, reqAbilities[i], spell);
                trainerSpell.reqAbility[i] = 0;
                continue;
            }

            trainerSpell.reqAbility[i] = reqAbilities[i];
        }

        trainerSpell.isProvidedReqLevel = trainerSpell.reqLevel > 0;

        // calculate learned spell for profession case when stored cast-spell
        trainerSpell.learnedSpell = spell;
        for (int i = 0; i < MAX_EFFECT_INDEX; ++i)
        {
            SpellEffectEntry const* spellEffect = spellinfo->GetSpellEffect(SpellEffectIndex(i));
            if (!spellEffect)
            {
                continue;
            }

            if (spellEffect->Effect == SPELL_EFFECT_LEARN_SPELL &&
                SpellMgr::IsProfessionOrRidingSpell(spellEffect->EffectTriggerSpell))
            {
                // prof spells sometime only additions to main spell learn that have level data
                for (int j = 0; j < MAX_EFFECT_INDEX; ++j)
                {
                    SpellEffectEntry const* spellEff = spellinfo->GetSpellEffect(SpellEffectIndex(j));
                    if (!spellEff)
                    {
                        continue;
                    }

                    if (spellEff->Effect == SPELL_EFFECT_LEARN_SPELL)
                    {
                        trainerSpell.learnedSpell = spellEff->EffectTriggerSpell;
                        break;
                    }
                }
                break;
            }
        }

        // already checked as valid spell so exist.
        SpellEntry const* learnSpellinfo = sSpellStore.LookupEntry(trainerSpell.learnedSpell);
        if (SpellMgr::IsProfessionSpell(trainerSpell.learnedSpell))
        {
            uint32 minLevel = sSpellMgr.GetProfessionSpellMinLevel(trainerSpell.learnedSpell);
            if (trainerSpell.reqLevel)
            {
                if (minLevel == trainerSpell.reqLevel)
                    ERROR_DB_STRICT_LOG("Table `%s` (Entry: %u) has redundant reqlevel %u (=prof reqlevel) for spell %u", tableName, entry, trainerSpell.reqLevel, spell);
                else
                    sLog.outErrorDb("Table `%s` (Entry: %u) has wrong redundant reqlevel %u (<>prof reqlevel %u) for spell %u", tableName, entry, trainerSpell.reqLevel, minLevel, spell);
            }
            else
            {
                trainerSpell.reqLevel = minLevel;
            }
        }
        // for non-prof. spell use spellLevel if not provided any
        else
        {
            if (trainerSpell.reqLevel)
            {
                if (trainerSpell.reqLevel == learnSpellinfo->GetSpellLevel())
                    ERROR_DB_STRICT_LOG("Table `%s` (Entry: %u) has redundant reqlevel %u (=spell level) for spell %u", tableName, entry, trainerSpell.reqLevel, spell);
            }
            else
            {
                trainerSpell.reqLevel = learnSpellinfo->GetSpellLevel();
            }
        }

        ++count;
    }

    m_trainerSpells->DeriveTrainerTypes(isTemplates);

    sLog.outString(">> Loaded %d trainer %sspells", count, isTemplates ? "template " : "");
    sLog.outString();
}

/**
 * @brief Loads trainer templates and validates creature references.
 */
void ObjectMgr::LoadTrainerTemplates()
{
    LoadTrainers("npc_trainer_template", true);

    // post loading check
    std::set<uint32> trainer_ids;
    bool hasErrored = false;

    for (CacheTrainerSpellMap::const_iterator tItr = m_trainerSpells->Templates().begin(); tItr != m_trainerSpells->Templates().end(); ++tItr)
    {
        trainer_ids.insert(tItr->first);
    }

    for (uint32 i = 1; i < sObjectMgr.GetCreatureTemplates().GetMaxEntry(); ++i)
    {
        if (CreatureInfo const* cInfo = ObjectMgr::GetCreatureTemplate(i))
        {
            if (cInfo->TrainerTemplateId)
            {
                if (m_trainerSpells->Find(true, cInfo->TrainerTemplateId))
                {
                    trainer_ids.erase(cInfo->TrainerTemplateId);
                }
                else
                {
                   sLog.outErrorDb("Creature (Entry: %u) has `TrainerTemplateId` = %u for nonexistent trainer template", cInfo->Entry, cInfo->TrainerTemplateId);
                    hasErrored = true;
                }
            }
        }
    }

    for (GossipMenuItemsMap::value_type const& item : m_gossipMenus->AllMenuItems())
    {
        if (uint32 trainerId = item.second.action_trainer_id)
        {
            if (m_trainerSpells->Find(true, trainerId))
            {
                trainer_ids.erase(trainerId);
            }
            else
            {
                sLog.outErrorDb("Table `gossip_menu_option` (MenuId: %u Id: %u) has `action_trainer_id` = %u for nonexistent trainer template", item.second.menu_id, item.second.id, trainerId);
                hasErrored = true;
            }
        }
    }

    for (std::set<uint32>::const_iterator tItr = trainer_ids.begin(); tItr != trainer_ids.end(); ++tItr)
    {
        sLog.outErrorDb("Table `npc_trainer_template` has trainer template %u not used by any trainers ", *tItr);
    }

    if (hasErrored || !trainer_ids.empty())                 // Append extra line in case of reported errors
    {
        sLog.outString();
    }
}

/**
 * @brief Loads vendor item data from a database table.
 *
 * @param tableName The source table name.
 * @param isTemplates true when loading vendor templates instead of direct vendor entries.
 */
void ObjectMgr::LoadVendors(char const* tableName, bool isTemplates)
{
    m_vendorItems->Clear(isTemplates);                       // For reload case

    std::set<uint32> skip_vendors;

    std::vector<VendorItemRow> rows = NpcDataRepository::QueryVendorItems(tableName);
    if (rows.empty())
    {
        BarGoLink bar(1);

        bar.step();

        sLog.outString(">> Loaded `%s`, table is empty!", tableName);
        sLog.outString();
        return;
    }

    BarGoLink bar(rows.size());

    uint32 count = 0;
    for (VendorItemRow const& row : rows)
    {
        bar.step();

        uint32 entry        = row.entry;
        uint32 item_id      = abs(row.item);
        uint8  type         = row.item > 0 ? VENDOR_ITEM_TYPE_ITEM : VENDOR_ITEM_TYPE_CURRENCY;
        uint32 maxcount     = row.maxcount;
        uint32 incrtime     = row.incrtime;
        uint32 ExtendedCost = row.extendedCost;
        uint16 conditionId  = row.conditionId;

        if (!IsVendorItemValid(isTemplates, tableName, entry, item_id, type, maxcount, incrtime, ExtendedCost, conditionId, NULL, &skip_vendors))
        {
            continue;
        }

        VendorItemData& vList = m_vendorItems->FindOrAdd(isTemplates, entry);

        vList.AddItem(item_id, type, maxcount, incrtime, ExtendedCost, conditionId);
        ++count;
    }

    sLog.outString(">> Loaded %u vendor %sitems", count, isTemplates ? "template " : "");
    sLog.outString();
}


/**
 * @brief Loads vendor templates and validates creature references.
 */
void ObjectMgr::LoadVendorTemplates()
{
    LoadVendors("npc_vendor_template", true);

    // post loading check
    std::set<uint32> vendor_ids;

    for (CacheVendorItemMap::const_iterator vItr = m_vendorItems->Templates().begin(); vItr != m_vendorItems->Templates().end(); ++vItr)
    {
        vendor_ids.insert(vItr->first);
    }

    for (uint32 i = 1; i < sObjectMgr.GetCreatureTemplates().GetMaxEntry(); ++i)
    {
        if (CreatureInfo const* cInfo = ObjectMgr::GetCreatureTemplate(i))
        {
            if (cInfo->VendorTemplateId)
            {
                if (m_vendorItems->Find(true, cInfo->VendorTemplateId))
                {
                    vendor_ids.erase(cInfo->VendorTemplateId);
                }
                else
                    sLog.outErrorDb("Creature (Entry: %u) has `VendorTemplateId` = %u for nonexistent vendor template", cInfo->Entry, cInfo->VendorTemplateId);
            }
        }
    }

    for (std::set<uint32>::const_iterator vItr = vendor_ids.begin(); vItr != vendor_ids.end(); ++vItr)
    {
        sLog.outErrorDb("Table `npc_vendor_template` has vendor template %u not used by any vendors ", *vItr);
    }
}
