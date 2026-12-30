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

#include "GuildRecipePackets.h"
#include "Opcodes.h"
#include "WorldPacket.h"

#include <map>
#include <vector>

void BuildGuildKnownRecipesPacket(WorldPacket& data, std::map<uint32, GuildRecipeMask> const& recipes)
{
    data.Initialize(SMSG_GUILD_KNOWN_RECIPES, 2 + recipes.size() * (4 + sizeof(GuildRecipeMask)));
    data.WriteBits(recipes.size(), 16);
    data.FlushBits();

    for (std::map<uint32, GuildRecipeMask>::value_type const& recipe : recipes)
    {
        data << uint32(recipe.first);
        data.append(recipe.second.data(), recipe.second.size());
    }
}

void BuildGuildMembersWithRecipePacket(WorldPacket& data, std::vector<ObjectGuid> const& members, uint32 skill, uint32 spell)
{
    data.Initialize(SMSG_GUILD_MEMBERS_WITH_RECIPE, 4 + members.size() * 9 + 8);
    data.WriteBits(members.size(), 26);
    for (ObjectGuid const& member : members)
    {
        data.WriteGuidMask<2, 3, 1, 6, 0, 7, 4, 5>(member);
    }
    data.FlushBits();

    for (ObjectGuid const& member : members)
    {
        data.WriteGuidBytes<1, 5, 6, 7, 2, 3, 0, 4>(member);
    }

    data << uint32(spell);
    data << uint32(skill);
}

void BuildGuildMemberRecipesPacket(WorldPacket& data, ObjectGuid member, GuildProfession const& profession)
{
    data.Initialize(SMSG_GUILD_MEMBER_RECIPES, 1 + 8 + 3 * 4 + sizeof(GuildRecipeMask));
    data.WriteGuidMask<0, 3, 7, 4, 6, 2, 1, 5>(member);
    data.FlushBits();

    data.WriteGuidBytes<0, 1, 7, 4, 5>(member);
    data << uint32(profession.value);
    data.append(profession.recipes.data(), profession.recipes.size());
    data.WriteGuidBytes<3, 6, 2>(member);
    data << uint32(profession.skill);
    data << uint32(profession.step);
}
