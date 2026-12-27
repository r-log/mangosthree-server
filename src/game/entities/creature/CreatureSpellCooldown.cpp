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
 * @file CreatureSpellCooldown.cpp
 * @brief Creature's spell and category cooldowns.
 */

#include "Creature.h"
#include "data/dbc/DBCStores.h"
#include "spells/SpellModMgr.h"
#include "spells/data/SpellMgr.h"

#include <algorithm>
#include <chrono>

namespace
{
    /**
     * @brief A pet's cooldown with its owner's cooldown modifiers: the flat ones first, then the percent ones of the
     * sum, never below 0.
     *
     * @param mods The owner's modifiers.
     * @param spellId The pet's spell.
     * @param cooldownMs The cooldown the client data gives.
     * @return The cooldown in milliseconds.
     */
    int32 ModifiedCooldown(SpellModMgr& mods, uint32 spellId, int32 cooldownMs)
    {
        // A percentage is skipped for a value of 0, so this sums the flat modifiers alone.
        int32 flat = 0;
        mods.ApplySpellMod(spellId, SPELLMOD_COOLDOWN, flat);

        // ApplySpellMod takes the percentage of the value it is handed and adds the flat sum to that.
        int32 modified = cooldownMs + flat;
        mods.ApplySpellMod(spellId, SPELLMOD_COOLDOWN, modified);
        return std::max<int32>(modified - flat, 0);
    }
}

time_t Creature::CooldownNowMs()
{
    return time_t(std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::system_clock::now().time_since_epoch()).count());
}

time_t Creature::CooldownEnd(time_t nowMs, int32 cooldownMs, bool wholeSeconds)
{
    if (wholeSeconds)
    {
        return (nowMs / IN_MILLISECONDS + cooldownMs / IN_MILLISECONDS) * IN_MILLISECONDS;
    }
    return nowMs + cooldownMs;
}

uint64 Creature::CooldownSaveSeconds(time_t endMs)
{
    return uint64((endMs + IN_MILLISECONDS - 1) / IN_MILLISECONDS);
}

/**
 * @brief Stores the end of a cooldown for a creature spell.
 *
 * @param spell_id The spell identifier.
 * @param endMs The cooldown's end, in milliseconds since the epoch.
 */
void Creature::_AddCreatureSpellCooldown(uint32 spell_id, time_t endMs)
{
    m_CreatureSpellCooldowns[spell_id] = endMs;
}

/**
 * @brief Stores the end of a spell category cooldown.
 *
 * @param category The spell category.
 * @param endMs The cooldown's end, in milliseconds since the epoch.
 */
void Creature::_AddCreatureCategoryCooldown(uint32 category, time_t endMs)
{
    m_CreatureCategoryCooldowns[category] = endMs;
}

/**
 * @brief Adds cooldown tracking for a creature spell and its category.
 *
 * A pet's cooldowns take its player owner's cooldown modifiers and count in milliseconds; another creature's count
 * in whole seconds.
 *
 * @param spellid The spell identifier.
 */
void Creature::AddCreatureSpellCooldown(uint32 spellid)
{
    SpellEntry const* spellInfo = sSpellStore.LookupEntry(spellid);
    if (!spellInfo)
    {
        return;
    }

    int32 cooldown = int32(GetSpellRecoveryTime(spellInfo));
    int32 categoryCooldown = int32(spellInfo->GetCategoryRecoveryTime());
    SpellModMgr* mods = IsPet() ? GetSpellMods() : NULL;
    time_t const now = CooldownNowMs();

    if (cooldown)
    {
        if (mods)
        {
            cooldown = ModifiedCooldown(*mods, spellid, cooldown);
        }
        _AddCreatureSpellCooldown(spellid, CooldownEnd(now, cooldown, !IsPet()));
    }

    if (uint32 category = spellInfo->GetCategory())
    {
        if (mods && categoryCooldown)
        {
            categoryCooldown = ModifiedCooldown(*mods, spellid, categoryCooldown);
        }
        _AddCreatureCategoryCooldown(category, CooldownEnd(now, categoryCooldown, !IsPet()));
    }
}

/**
 * @brief Checks whether a spell category cooldown is still active.
 *
 * @param spell_id The spell identifier.
 * @return true if the category cooldown is active; otherwise, false.
 */
bool Creature::HasCategoryCooldown(uint32 spell_id) const
{
    SpellEntry const* spellInfo = sSpellStore.LookupEntry(spell_id);
    if (!spellInfo)
    {
        return false;
    }

    CreatureSpellCooldowns::const_iterator itr = m_CreatureCategoryCooldowns.find(spellInfo->GetCategory());
    return itr != m_CreatureCategoryCooldowns.end() && itr->second > CooldownNowMs();
}

/**
 * @brief Gets the remaining cooldown delay for a creature spell.
 *
 * @param spellId The spell identifier.
 * @return Remaining cooldown in milliseconds.
 */
uint32 Creature::GetCreatureSpellCooldownDelay(uint32 spellId) const
{
    CreatureSpellCooldowns::const_iterator itr = m_CreatureSpellCooldowns.find(spellId);
    time_t const now = CooldownNowMs();
    return uint32(itr != m_CreatureSpellCooldowns.end() && itr->second > now ? itr->second - now : 0);
}

/**
 * @brief Checks whether a spell or its category is currently on cooldown.
 *
 * @param spell_id The spell identifier.
 * @return true if a cooldown is active; otherwise, false.
 */
bool Creature::HasSpellCooldown(uint32 spell_id) const
{
    CreatureSpellCooldowns::const_iterator itr = m_CreatureSpellCooldowns.find(spell_id);
    return (itr != m_CreatureSpellCooldowns.end() && itr->second > CooldownNowMs()) || HasCategoryCooldown(spell_id);
}
