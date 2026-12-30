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

#include "GuildRecipeHandlers.h"
#include "entities/player/Player.h"
#include "entities/player/PlayerRegistry.h"
#include "session/WorldSession.h"
#include "session/packets/social/GuildRecipePackets.h"
#include "social/guilds/Guild.h"
#include "social/guilds/GuildMgr.h"
#include "spells/data/SpellMgr.h"
#include "Log/Log.h"
#include "WorldPacket.h"

#include <map>
#include <vector>

namespace
{
    /// A member's professions with their recipes: an online member's as he has them now.
    GuildProfessions ProfessionsOf(MemberSlot const& member)
    {
        Player* player = sPlayerRegistry.Find(member.guid);
        return player ? ReadGuildProfessions(*player, true) : member.professions;
    }
}

/**
 * @brief Handles CMSG_GUILD_QUERY_RECIPES: every recipe any member knows, by profession.
 *
 * @param recv_data The guild's guid; the sender's own guild is answered.
 */
void GuildRecipeHandlers::HandleGuildQueryRecipes(WorldSession& session, WorldPacket& recv_data)
{
    ObjectGuid guildGuid;
    recv_data.ReadGuidMask<5, 6, 1, 4, 2, 7, 0, 3>(guildGuid);
    recv_data.ReadGuidBytes<3, 1, 0, 5, 4, 2, 6, 7>(guildGuid);

    DEBUG_LOG("WORLD: Received opcode CMSG_GUILD_QUERY_RECIPES");

    Guild const* guild = sGuildMgr.GetGuildById(session.GetPlayer()->GetGuildId());
    if (!guild)
    {
        return;
    }

    std::map<uint32, GuildRecipeMask> recipes;
    for (Guild::MemberList::value_type const& member : guild->GetMembers())
    {
        for (GuildProfession const& profession : ProfessionsOf(member.second))
        {
            if (profession.skill)
            {
                GuildRecipeMask& mask = recipes[profession.skill];
                for (size_t i = 0; i < mask.size(); ++i)
                {
                    mask[i] |= profession.recipes[i];
                }
            }
        }
    }

    WorldPacket data;
    BuildGuildKnownRecipesPacket(data, recipes);
    session.SendPacket(&data);
}

/**
 * @brief Handles CMSG_GUILD_QUERY_MEMBERS_FOR_RECIPE: the members who know one recipe.
 *
 * @param recv_data The recipe's spell and skill, the client's bit for it and the guild's guid.
 */
void GuildRecipeHandlers::HandleGuildQueryMembersForRecipe(WorldSession& session, WorldPacket& recv_data)
{
    uint32 spell, skill;
    recv_data >> spell >> skill;
    recv_data >> Unused<uint32>();                          // the recipe's bit, which the spell names too
    ObjectGuid guildGuid;
    recv_data.ReadGuidMask<4, 1, 0, 3, 6, 7, 5, 2>(guildGuid);
    recv_data.ReadGuidBytes<1, 6, 5, 0, 3, 7, 2, 4>(guildGuid);

    DEBUG_LOG("WORLD: Received opcode CMSG_GUILD_QUERY_MEMBERS_FOR_RECIPE");

    Guild const* guild = sGuildMgr.GetGuildById(session.GetPlayer()->GetGuildId());
    if (!guild)
    {
        return;
    }

    uint32 const bit = GuildRecipeBit(skill, spell);
    std::vector<ObjectGuid> members;
    for (Guild::MemberList::value_type const& member : guild->GetMembers())
    {
        if (Player* online = sPlayerRegistry.Find(member.second.guid))
        {
            if (bit && IsPrimaryProfessionSkill(skill) && online->GetSkillValue(skill) && online->HasSpell(spell))
            {
                members.push_back(member.second.guid);
            }
            continue;
        }
        for (GuildProfession const& profession : member.second.professions)
        {
            if (profession.skill == skill && HasGuildRecipeBit(profession.recipes, bit))
            {
                members.push_back(member.second.guid);
            }
        }
    }

    WorldPacket data;
    BuildGuildMembersWithRecipePacket(data, members, skill, spell);
    session.SendPacket(&data);
}

/**
 * @brief Handles CMSG_GUILD_QUERY_MEMBER_RECIPES: one member's recipes of one profession.
 *
 * @param recv_data The skill, then the guild's and the member's guids with their bytes interleaved.
 */
void GuildRecipeHandlers::HandleGuildQueryMemberRecipes(WorldSession& session, WorldPacket& recv_data)
{
    uint32 skill;
    recv_data >> skill;

    ObjectGuid guildGuid, memberGuid;
    recv_data.ReadGuidMask<2>(memberGuid);
    recv_data.ReadGuidMask<1>(guildGuid);
    recv_data.ReadGuidMask<1>(memberGuid);
    recv_data.ReadGuidMask<0, 6>(guildGuid);
    recv_data.ReadGuidMask<7>(memberGuid);
    recv_data.ReadGuidMask<4, 3, 7>(guildGuid);
    recv_data.ReadGuidMask<5, 0>(memberGuid);
    recv_data.ReadGuidMask<5>(guildGuid);
    recv_data.ReadGuidMask<3, 6>(memberGuid);
    recv_data.ReadGuidMask<2>(guildGuid);
    recv_data.ReadGuidMask<4>(memberGuid);

    recv_data.ReadGuidBytes<2, 6>(memberGuid);
    recv_data.ReadGuidBytes<4, 2>(guildGuid);
    recv_data.ReadGuidBytes<1>(memberGuid);
    recv_data.ReadGuidBytes<7, 3, 1>(guildGuid);
    recv_data.ReadGuidBytes<3, 0>(memberGuid);
    recv_data.ReadGuidBytes<0>(guildGuid);
    recv_data.ReadGuidBytes<7, 4>(memberGuid);
    recv_data.ReadGuidBytes<5, 6>(guildGuid);
    recv_data.ReadGuidBytes<5>(memberGuid);

    DEBUG_LOG("WORLD: Received opcode CMSG_GUILD_QUERY_MEMBER_RECIPES");

    Guild* guild = sGuildMgr.GetGuildById(session.GetPlayer()->GetGuildId());
    MemberSlot const* member = guild ? guild->GetMemberSlot(memberGuid) : nullptr;
    if (!member)
    {
        return;
    }

    for (GuildProfession const& profession : ProfessionsOf(*member))
    {
        if (profession.skill && profession.skill == skill)
        {
            WorldPacket data;
            BuildGuildMemberRecipesPacket(data, member->guid, profession);
            session.SendPacket(&data);
            return;
        }
    }
}
