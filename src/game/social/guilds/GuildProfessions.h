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

#ifndef MANGOS_H_GUILDPROFESSIONS
#define MANGOS_H_GUILDPROFESSIONS

#include "Platform/Define.h"

#include <array>

class Player;

/// The recipes of one profession as the client keeps them: one bit for each recipe, numbered by
/// SkillLineAbility.dbc's UniqueBit, the lowest bit of each byte first.
typedef std::array<uint8, 300> GuildRecipeMask;

/// One primary profession of a guild member; an empty one has no skill.
struct GuildProfession
{
    uint32 skill = 0;
    uint32 value = 0;                                       // the skill value, without bonuses
    uint32 step = 0;                                        // the rank: 1 apprentice, a step per 75 points of maximum
    GuildRecipeMask recipes{};
};

/// A member's two primary professions, as the guild keeps them while he is offline.
typedef std::array<GuildProfession, 2> GuildProfessions;

/// Sets the bit of a recipe; 0, which no recipe has, and a bit past the mask are left out.
void SetGuildRecipeBit(GuildRecipeMask& mask, uint32 bit);
bool HasGuildRecipeBit(GuildRecipeMask const& mask, uint32 bit);

/// The bit of `spell` in the mask of `skill`, 0 when the spell is no recipe of it.
uint32 GuildRecipeBit(uint32 skill, uint32 spell);

/// Takes a saved skill into a free profession; a skill that is no primary profession is left out.
void AddGuildProfession(GuildProfessions& professions, uint32 skill, uint32 value, uint32 maxValue);
/// Marks `spell` in the profession it is a recipe of, if the member has it.
void AddGuildRecipe(GuildProfessions& professions, uint32 spell);

/// The player's professions, and their recipes when `recipes` is set (it reads every spell he knows).
GuildProfessions ReadGuildProfessions(Player const& player, bool recipes);

#endif
