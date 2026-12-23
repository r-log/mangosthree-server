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
 * @file SpellMgrLookups.cpp
 * @brief SpellMgr's lookups into its loaded spell tables, the pet aura entries and their defaults.
 */

#include <cstring>
#include <map>
#include "spells/data/SpellMgr.h"

uint32 PetAura::GetAura(uint32 petEntry) const
{
    std::map<uint32, uint32>::const_iterator itr = auras.find(petEntry);
    if (itr != auras.end())
    {
        return itr->second;
    }
    else
    {
        std::map<uint32, uint32>::const_iterator itr2 = auras.find(0);
        if (itr2 != auras.end())
        {
            return itr2->second;
        }
        else
        {
            return 0;
        }
    }
}

uint32 SpellMgr::GetSpellElixirMask(uint32 spellid) const
{
    SpellElixirMap::const_iterator itr = mSpellElixirs.find(spellid);
    if (itr == mSpellElixirs.end())
    {
        return 0x0;
    }

    return itr->second;
}

SpellSpecific SpellMgr::GetSpellElixirSpecific(uint32 spellid) const
{
    uint32 mask = GetSpellElixirMask(spellid);

    // flasks must have all bits set from ELIXIR_FLASK_MASK
    if ((mask & ELIXIR_FLASK_MASK) == ELIXIR_FLASK_MASK)
    {
        return SPELL_FLASK_ELIXIR;
    }
    else if (mask & ELIXIR_BATTLE_MASK)
    {
        return SPELL_BATTLE_ELIXIR;
    }
    else if (mask & ELIXIR_GUARDIAN_MASK)
    {
        return SPELL_GUARDIAN_ELIXIR;
    }
    else if (mask & ELIXIR_WELL_FED)
    {
        return SPELL_WELL_FED;
    }
    else
    {
        return SPELL_NORMAL;
    }
}

SpellThreatEntry const* SpellMgr::GetSpellThreatEntry(uint32 spellid) const
{
    SpellThreatMap::const_iterator itr = mSpellThreatMap.find(spellid);
    if (itr != mSpellThreatMap.end())
    {
        return &itr->second;
    }

    return NULL;
}

float SpellMgr::GetSpellThreatMultiplier(SpellEntry const* spellInfo) const
{
    if (!spellInfo)
    {
        return 1.0f;
    }

    if (SpellThreatEntry const* entry = GetSpellThreatEntry(spellInfo->ID))
    {
        return entry->multiplier;
    }

    return 1.0f;
}

SpellProcEventEntry const* SpellMgr::GetSpellProcEvent(uint32 spellId) const
{
    SpellProcEventMap::const_iterator itr = mSpellProcEventMap.find(spellId);
    if (itr != mSpellProcEventMap.end())
    {
        return &itr->second;
    }
    return NULL;
}

float SpellMgr::GetItemEnchantProcChance(uint32 spellid) const
{
    SpellProcItemEnchantMap::const_iterator itr = mSpellProcItemEnchantMap.find(spellid);
    if (itr == mSpellProcItemEnchantMap.end())
    {
        return 0.0f;
    }

    return itr->second;
}

SpellBonusEntry const* SpellMgr::GetSpellBonusData(uint32 spellId) const
{
    // Lookup data
    SpellBonusMap::const_iterator itr = mSpellBonusMap.find(spellId);
    if (itr != mSpellBonusMap.end())
    {
        return &itr->second;
    }

    return NULL;
}

SpellTargetPosition const* SpellMgr::GetSpellTargetPosition(uint32 spell_id) const
{
    SpellTargetPositionMap::const_iterator itr = mSpellTargetPositions.find(spell_id);
    if (itr != mSpellTargetPositions.end())
    {
        return &itr->second;
    }
    return NULL;
}

SpellChainNode const* SpellMgr::GetSpellChainNode(uint32 spell_id) const
{
    SpellChainMap::const_iterator itr = mSpellChains.find(spell_id);
    if (itr == mSpellChains.end())
    {
        return NULL;
    }

    return &itr->second;
}

uint32 SpellMgr::GetFirstSpellInChain(uint32 spell_id) const
{
    if (SpellChainNode const* node = GetSpellChainNode(spell_id))
    {
        return node->first;
    }

    return spell_id;
}

uint32 SpellMgr::GetPrevSpellInChain(uint32 spell_id) const
{
    if (SpellChainNode const* node = GetSpellChainNode(spell_id))
    {
        return node->prev;
    }

    return 0;
}

uint8 SpellMgr::GetSpellRank(uint32 spell_id) const
{
    if (SpellChainNode const* node = GetSpellChainNode(spell_id))
    {
        return node->rank;
    }

    return 0;
}

bool SpellMgr::IsHighRankOfSpell(uint32 spell1, uint32 spell2) const
{
    SpellChainMap::const_iterator itr = mSpellChains.find(spell1);

    uint32 rank2 = GetSpellRank(spell2);

    // not ordered correctly by rank value
    if (itr == mSpellChains.end() || !rank2 || itr->second.rank <= rank2)
    {
        return false;
    }

    // check present in same rank chain
    for (; itr != mSpellChains.end(); itr = mSpellChains.find(itr->second.prev))
        if (itr->second.prev == spell2)
        {
            return true;
        }

    return false;
}

SpellLearnSkillNode const* SpellMgr::GetSpellLearnSkill(uint32 spell_id) const
{
    SpellLearnSkillMap::const_iterator itr = mSpellLearnSkills.find(spell_id);
    if (itr != mSpellLearnSkills.end())
    {
        return &itr->second;
    }
    else
    {
        return NULL;
    }
}

bool SpellMgr::IsSpellLearnToSpell(uint32 spell_id1, uint32 spell_id2) const
{
    SpellLearnSpellMapBounds bounds = GetSpellLearnSpellMapBounds(spell_id1);
    for (SpellLearnSpellMap::const_iterator i = bounds.first; i != bounds.second; ++i)
        if (i->second.spell == spell_id2)
        {
            return true;
        }
    return false;
}

PetAura const* SpellMgr::GetPetAura(uint32 spell_id, SpellEffectIndex eff)
{
    SpellPetAuraMap::const_iterator itr = mSpellPetAuraMap.find((spell_id << 8) + eff);
    if (itr != mSpellPetAuraMap.end())
    {
        return &itr->second;
    }
    else
    {
        return NULL;
    }
}

PetLevelupSpellSet const* SpellMgr::GetPetLevelupSpellList(uint32 petFamily) const
{
    PetLevelupSpellMap::const_iterator itr = mPetLevelupSpellMap.find(petFamily);
    if (itr != mPetLevelupSpellMap.end())
    {
        return &itr->second;
    }
    else
    {
        return NULL;
    }
}

PetDefaultSpellsEntry const* SpellMgr::GetPetDefaultSpellsEntry(int32 id) const
{
    PetDefaultSpellsMap::const_iterator itr = mPetDefaultSpellsMap.find(id);
    if (itr != mPetDefaultSpellsMap.end())
    {
        return &itr->second;
    }
    return NULL;
}

PetDefaultSpellsEntry::PetDefaultSpellsEntry()
{
    memset(&spellid, 0, sizeof(spellid));
}
