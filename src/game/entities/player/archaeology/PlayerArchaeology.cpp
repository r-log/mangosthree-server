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

/// @file PlayerArchaeology.cpp
/// @brief The owner's side of Archaeology: loading, saving and the client's fields.

#include "PlayerArchaeology.h"
#include "data/hooks/GameConfig.h"
#include "data/world/ArchaeologyStore.h"
#include "entities/player/Player.h"
#include "persistence/characters/ArchaeologyRepository.h"
#include "persistence/characters/CharacterRepository.h"
#include "entities/player/PlayerSession.h"
#include "Utilities/Util.h"

#include <memory>

namespace
{
    constexpr uint32 RESEARCH_SLOTS = 16;       ///< projects and dig sites the client's fields hold

    /// Fills or forgets according to the skill, and shows the result.
    void Apply(Player& player)
    {
        ArchaeologyCatalog const& catalog = sArchaeologyStore.Catalog();
        ArchaeologyMgr& mgr = PlayerArchaeology::MgrOf(player);
        if (player.HasSkill(SKILL_ARCHAEOLOGY))
        {
            mgr.Fill(catalog, PlayerArchaeology::ChoiceFor(player), PlayerArchaeology::Roll);
        }
        else
        {
            mgr.Clear();
        }
        PlayerArchaeology::WriteFields(player);
    }
}

namespace PlayerArchaeology
{
    ArchaeologyMgr& MgrOf(Player& player)
    {
        if (!player.m_archaeology)
        {
            player.m_archaeology = std::make_shared<ArchaeologyMgr>();
        }
        return *player.m_archaeology;
    }

    uint32 Roll(uint32 min, uint32 max)
    {
        return urand(min, max);
    }

    ArchaeologyMgr::Choice ChoiceFor(Player const& player)
    {
        ArchaeologyMgr::Choice choice;
        choice.skill = player.GetPureSkillValue(SKILL_ARCHAEOLOGY);
        choice.level = player.getLevel();
        choice.rareChance = sGameConfig.getConfig(CONFIG_UINT32_ARCHAEOLOGY_RARE_CHANCE);
        choice.doneRaceWeight = sGameConfig.getConfig(CONFIG_UINT32_ARCHAEOLOGY_DONE_RACE_WEIGHT);
        return choice;
    }

    void WriteFields(Player& player)
    {
        ArchaeologyCatalog const& catalog = sArchaeologyStore.Catalog();
        ArchaeologyMgr const& mgr = MgrOf(player);

        uint16 projects[RESEARCH_SLOTS] = { 0 };
        for (auto const& [branchId, project] : mgr.Projects())
        {
            ArchaeologyBranch const* branch = catalog.Branch(branchId);
            if (branch && branch->slot < RESEARCH_SLOTS)
            {
                projects[branch->slot] = uint16(project);
            }
        }

        uint16 sites[RESEARCH_SLOTS] = { 0 };
        uint32 count = 0;
        for (auto const& [site, held] : mgr.Sites())
        {
            if (count < RESEARCH_SLOTS)
            {
                sites[count++] = uint16(site);
            }
        }

        for (uint32 i = 0; i < RESEARCH_SLOTS; ++i)
        {
            player.SetUInt16Value(uint16(PLAYER_FIELD_RESEARCHING_1 + i / 2), uint8(i % 2), projects[i]);
            player.SetUInt16Value(uint16(PLAYER_FIELD_RESERACH_SITE_1 + i / 2), uint8(i % 2), sites[i]);
        }
    }

    void Refresh(Player& player)
    {
        if (!player.GetSession()->PlayerLoading())
        {
            Apply(player);
        }
    }

    void Load(Player& player, SqlQueryHolder* holder)
    {
        ArchaeologyRows const rows = ArchaeologyRepository::ReadHolder(holder, PLAYER_LOGIN_QUERY_LOADARCHAEOLOGYSITES,
                                     PLAYER_LOGIN_QUERY_LOADARCHAEOLOGYPROJECTS, PLAYER_LOGIN_QUERY_LOADARCHAEOLOGYHISTORY);
        MgrOf(player).Load(sArchaeologyStore.Catalog(), rows);
        Apply(player);
    }

    void Save(Player& player)
    {
        if (!player.m_archaeology)
        {
            return;
        }
        ArchaeologyChanges const changes = player.m_archaeology->TakeChanges();
        if (!changes.Empty())
        {
            ArchaeologyRepository::Save(player.GetGUIDLow(), changes);
        }
    }
}
