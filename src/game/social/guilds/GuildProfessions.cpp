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

#include "GuildProfessions.h"
#include "data/dbc/DBCStores.h"
#include "spells/data/SpellMgr.h"

void SetGuildRecipeBit(GuildRecipeMask& mask, uint32 bit)
{
    if (bit && bit / 8 < mask.size())
    {
        mask[bit / 8] |= uint8(1 << (bit % 8));
    }
}

bool HasGuildRecipeBit(GuildRecipeMask const& mask, uint32 bit)
{
    return bit && bit / 8 < mask.size() && (mask[bit / 8] & (1 << (bit % 8))) != 0;
}

uint32 GuildRecipeBit(uint32 skill, uint32 spell)
{
    SkillLineAbilityMapBounds const bounds = sSpellMgr.GetSkillLineAbilityMapBounds(spell);
    for (SkillLineAbilityMap::const_iterator itr = bounds.first; itr != bounds.second; ++itr)
    {
        if (itr->second->SkillLine == skill)
        {
            return itr->second->UniqueBit;
        }
    }
    return 0;
}

void AddGuildProfession(GuildProfessions& professions, uint32 skill, uint32 value, uint32 maxValue)
{
    if (!IsPrimaryProfessionSkill(skill))
    {
        return;
    }

    for (GuildProfession& profession : professions)
    {
        if (!profession.skill || profession.skill == skill)
        {
            profession.skill = skill;
            profession.value = value;
            profession.step = maxValue / 75;
            return;
        }
    }
}

void AddGuildRecipe(GuildProfessions& professions, uint32 spell)
{
    for (GuildProfession& profession : professions)
    {
        if (profession.skill)
        {
            SetGuildRecipeBit(profession.recipes, GuildRecipeBit(profession.skill, spell));
        }
    }
}
