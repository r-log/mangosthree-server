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
 * @file SpellMgrPet.cpp
 * @brief SpellMgr's pet aura, pet level-up spell and default pet spell loaders.
 */

#include "Utilities/Errors.h"
#include "spells/data/SpellMgr.h"
#include "spells/data/SpellAuraDefines.h"
#include "spells/data/tables/SummonPetTables.h"
#include "data/world/ObjectMgr.h"
#include "Database/DatabaseEnv.h"
#include "Log/Log.h"
#include "Utilities/ProgressBar.h"
#include "data/dbc/DBCStores.h"
#include "persistence/world/spells/SpellDataRepository.h"

/**
 * @brief Loads spell pet aura mappings from the database.
 */
void SpellMgr::LoadSpellPetAuras()
{
    mSpellPetAuraMap.clear();                               // need for reload case

    uint32 count = 0;

    std::vector<SpellPetAuraRow> rows = SpellDataRepository::QueryPetAuras();
    if (rows.empty())
    {
        BarGoLink bar(1);
        bar.step();
        sLog.outString(">> Loaded %u spell pet auras", count);
        sLog.outString();
        return;
    }

    BarGoLink bar(rows.size());

    for (SpellPetAuraRow const& row : rows)
    {
        bar.step();

        uint32 spell = row.spell;
        SpellEffectIndex eff = SpellEffectIndex(row.effectId);
        uint32 pet = row.pet;
        uint32 aura = row.aura;

        if (eff >= MAX_EFFECT_INDEX)
        {
            sLog.outErrorDb("Spell %u listed in `spell_pet_auras` with wrong spell effect index (%u)", spell, eff);
            continue;
        }

        SpellPetAuraMap::iterator itr = mSpellPetAuraMap.find((spell << 8) + eff);
        if (itr != mSpellPetAuraMap.end())
        {
            itr->second.AddAura(pet, aura);
        }
        else
        {
            SpellEntry const* spellInfo = sSpellStore.LookupEntry(spell);
            if (!spellInfo)
            {
                sLog.outErrorDb("Spell %u listed in `spell_pet_auras` does not exist", spell);
                continue;
            }

            SpellEffectEntry const* spellEffect = spellInfo->GetSpellEffect(eff);
            if (!spellEffect || (spellEffect->Effect != SPELL_EFFECT_DUMMY &&
               (spellEffect->Effect != SPELL_EFFECT_APPLY_AURA ||
                spellEffect->EffectAura != SPELL_AURA_DUMMY)))
            {
                sLog.outError("Spell %u listed in `spell_pet_auras` does not have dummy aura or dummy effect", spell);
                continue;
            }

            SpellEntry const* spellInfo2 = sSpellStore.LookupEntry(aura);
            if (!spellInfo2)
            {
                sLog.outErrorDb("Aura %u listed in `spell_pet_auras` does not exist", aura);
                continue;
            }

            PetAura pa(pet, aura, spellEffect->ImplicitTarget_0 == TARGET_PET, spellEffect->CalculateSimpleValue());
            mSpellPetAuraMap[(spell << 8) + eff] = pa;
        }

        ++count;
    }

    sLog.outString(">> Loaded %u spell pet auras", count);
    sLog.outString();
}

void SpellMgr::LoadPetLevelupSpellMap()
{
    uint32 count = 0;
    uint32 family_count = 0;

    for (uint32 i = 0; i < sCreatureFamilyStore.GetNumRows(); ++i)
    {
        CreatureFamilyEntry const* creatureFamily = sCreatureFamilyStore.LookupEntry(i);
        if (!creatureFamily)                                // not exist
        {
            continue;
        }

        for (uint32 j = 0; j < sSkillLineAbilityStore.GetNumRows(); ++j)
        {
            SkillLineAbilityEntry const* skillLine = sSkillLineAbilityStore.LookupEntry(j);
            if (!skillLine)
            {
                continue;
            }

            if (skillLine->SkillLine != creatureFamily->SkillLine[0] &&
                    (!creatureFamily->SkillLine[1] || skillLine->SkillLine != creatureFamily->SkillLine[1]))
                continue;

            if (skillLine->AcquireMethod != ABILITY_LEARNED_ON_GET_RACE_OR_CLASS_SKILL)
            {
                continue;
            }

            SpellEntry const* spell = sSpellStore.LookupEntry(skillLine->Spell);
            if (!spell || Spells::GhoulStrike(spell->ID))   // not exist, or cast by an ability and never learnt
            {
                continue;
            }

            PetLevelupSpellSet& spellSet = mPetLevelupSpellMap[creatureFamily->ID];
            if (spellSet.empty())
            {
                ++family_count;
            }

            spellSet.insert(PetLevelupSpellSet::value_type(spell->GetSpellLevel(),spell->ID));
            count++;
        }
    }

    sLog.outString(">> Loaded %u pet levelup and default spells for %u families", count, family_count);
    sLog.outString();
}

bool SpellMgr::LoadPetDefaultSpells_helper(CreatureInfo const* cInfo, PetDefaultSpellsEntry& petDefSpells)
{
    // skip empty list;
    bool have_spell = false;
    for (int j = 0; j < MAX_CREATURE_SPELL_DATA_SLOT; ++j)
    {
        if (petDefSpells.spellid[j])
        {
            have_spell = true;
            break;
        }
    }
    if (!have_spell)
    {
        return false;
    }

    // remove duplicates with levelupSpells if any
    if (PetLevelupSpellSet const* levelupSpells = cInfo->Family ? GetPetLevelupSpellList(cInfo->Family) : NULL)
    {
        for (int j = 0; j < MAX_CREATURE_SPELL_DATA_SLOT; ++j)
        {
            if (!petDefSpells.spellid[j])
            {
                continue;
            }

            for (PetLevelupSpellSet::const_iterator itr = levelupSpells->begin(); itr != levelupSpells->end(); ++itr)
            {
                if (itr->second == petDefSpells.spellid[j])
                {
                    petDefSpells.spellid[j] = 0;
                    break;
                }
            }
        }
    }

    // skip empty list;
    have_spell = false;
    for (int j = 0; j < MAX_CREATURE_SPELL_DATA_SLOT; ++j)
    {
        if (petDefSpells.spellid[j])
        {
            have_spell = true;
            break;
        }
    }

    return have_spell;
}

void SpellMgr::LoadPetDefaultSpells()
{
    MANGOS_ASSERT(MAX_CREATURE_SPELL_DATA_SLOT <= CREATURE_MAX_SPELLS);

    mPetDefaultSpellsMap.clear();

    uint32 countCreature = 0;
    uint32 countData = 0;

    for (uint32 i = 0; i < sObjectMgr.GetCreatureTemplates().GetMaxEntry(); ++i)
    {
        CreatureInfo const* cInfo = ObjectMgr::GetCreatureTemplate(i);
        if (!cInfo)
        {
            continue;
        }

        if (!cInfo->PetSpellDataId)
        {
            continue;
        }

        // for creature with PetSpellDataId get default pet spells from dbc
        CreatureSpellDataEntry const* spellDataEntry = sCreatureSpellDataStore.LookupEntry(cInfo->PetSpellDataId);
        if (!spellDataEntry)
        {
            continue;
        }

        int32 petSpellsId = -(int32)cInfo->PetSpellDataId;
        PetDefaultSpellsEntry petDefSpells;
        for (int j = 0; j < MAX_CREATURE_SPELL_DATA_SLOT; ++j)
        {
            petDefSpells.spellid[j] = spellDataEntry->Spells[j];
        }

        if (LoadPetDefaultSpells_helper(cInfo, petDefSpells))
        {
            mPetDefaultSpellsMap[petSpellsId] = petDefSpells;
            ++countData;
        }
    }

    // different summon spells
    for (uint32 i = 0; i < sSpellStore.GetNumRows(); ++i)
    {
        SpellEntry const* spellEntry = sSpellStore.LookupEntry(i);
        if (!spellEntry)
        {
            continue;
        }

        for (int k = 0; k < MAX_EFFECT_INDEX; ++k)
        {
            SpellEffectEntry const* spellEffect = spellEntry->GetSpellEffect(SpellEffectIndex(k));
            if (!spellEffect)
            {
                continue;
            }

            if (spellEffect->Effect==SPELL_EFFECT_SUMMON || spellEffect->Effect==SPELL_EFFECT_SUMMON_PET)
            {
                uint32 creature_id = spellEffect->EffectMiscValue_0;
                CreatureInfo const* cInfo = ObjectMgr::GetCreatureTemplate(creature_id);
                if (!cInfo)
                {
                    continue;
                }

                // already loaded
                if (cInfo->PetSpellDataId)
                {
                    continue;
                }

                // for creature without PetSpellDataId get default pet spells from creature_template
                int32 petSpellsId = cInfo->Entry;
                if (mPetDefaultSpellsMap.find(cInfo->Entry) != mPetDefaultSpellsMap.end())
                {
                    continue;
                }

                PetDefaultSpellsEntry petDefSpells;
                if (CreatureTemplateSpells const* templateSpells = ObjectMgr::GetCreatureTemplateSpells(cInfo->Entry))
                    for (int j = 0; j < MAX_CREATURE_SPELL_DATA_SLOT; ++j)
                    {
                        petDefSpells.spellid[j] = templateSpells->spells[j];
                    }

                if (LoadPetDefaultSpells_helper(cInfo, petDefSpells))
                {
                    mPetDefaultSpellsMap[petSpellsId] = petDefSpells;
                    ++countCreature;
                }
            }
        }
    }

    sLog.outString(">> Loaded addition spells for %u pet spell data entries and %u summonable creature templates", countData, countCreature);
    sLog.outString();
}
