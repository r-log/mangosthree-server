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
#include "data/dbc/DBCStores.h"
#include "data/hooks/GameConfig.h"
#include "economy/LootMgr.h"
#include "data/world/ArchaeologyStore.h"
#include "entities/player/Player.h"
#include "persistence/characters/ArchaeologyRepository.h"
#include "persistence/characters/CharacterRepository.h"
#include "maps/Map.h"
#include "Log/Log.h"
#include "entities/gameobject/GameObject.h"
#include "entities/player/ClientCallbacks.h"
#include "entities/player/PlayerClientFacts.h"
#include "entities/player/inventory/CurrencyMgr.h"
#include "entities/player/inventory/InventoryMgr.h"
#include "entities/player/PlayerSession.h"
#include "entities/player/achievements/AchievementMgr.h"
#include "entities/unit/UnitAuras.h"
#include "spells/data/SpellAuraDefines.h"
#include "Utilities/MathDefines.h"
#include "Utilities/Util.h"
#include "Utilities/WorldClock.h"

#include <algorithm>
#include <cmath>
#include <memory>

namespace
{
    constexpr uint32 RESEARCH_SLOTS = 16;       ///< projects and dig sites the client's fields hold

    constexpr uint32 SURVEY_TOOL_GREEN = 204272;
    constexpr uint32 SURVEY_TOOL_YELLOW = 206589;
    constexpr uint32 SURVEY_TOOL_RED = 206590;

    // gameobject_template data of a find, beyond what the chest struct names
    constexpr uint32 FIND_DATA_XP_LEVEL = 18;           ///< the level its experience is counted to
    constexpr uint32 FIND_DATA_XP_DIFFICULTY = 19;      ///< the QuestXP.dbc column
    constexpr uint32 FIND_DATA_TRIVIAL_SKILL = 24;      ///< no skill from this Archaeology on

    /// The currency's counts per unit.
    uint32 PrecisionOf(uint32 currency)
    {
        CurrencyTypesEntry const* entry = sCurrencyTypesStore.LookupEntry(currency);
        return entry ? uint32(entry->GetPrecision()) : 1;
    }

    /// Takes the object out of the world, when it is still there.
    void Remove(Player& player, ObjectGuid& guid)
    {
        if (!guid)
        {
            return;
        }
        if (player.IsInWorld())
        {
            GameObject* object = player.GetMap()->GetGameObject(guid);
            // the guid is one of the map it was made on: on another it may name somebody else's
            if (object && object->onlySeenBy == player.GetObjectGuid())
            {
                object->SetRespawnTime(0);
                object->Delete();
            }
        }
        guid.Clear();
    }

    /// Puts an object into the character's map that only this character sees, for `seconds`.
    ObjectGuid Show(Player& player, uint32 entry, float x, float y, float z, float angle, uint32 seconds)
    {
        Map* map = player.GetMap();
        GameObject* object = new GameObject;
        if (!object->Create(map->GenerateLocalLowGuid(HIGHGUID_GAMEOBJECT), entry, map, player.GetPhaseMask(), x, y, z, angle))
        {
            sLog.outErrorDb("Archaeology: game object %u could not be made.", entry);
            delete object;
            return ObjectGuid();
        }
        object->onlySeenBy = player.GetObjectGuid();
        object->SetRespawnTime(seconds);
        object->SetSpawnedByDefault(false);
        map->Add(object);
        object->AIM_Initialize();
        return object->GetObjectGuid();
    }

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
            Remove(player, mgr.tool);
            Remove(player, mgr.find);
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

    bool IsAtDigSite(Player& player)
    {
        return MgrOf(player).SiteAt(sArchaeologyStore.Catalog(), player.GetMapId(), player.Where().X(), player.Where().Y()) != 0;
    }

    void Survey(Player& player)
    {
        ArchaeologyCatalog const& catalog = sArchaeologyStore.Catalog();
        ArchaeologyMgr& mgr = MgrOf(player);
        float const x = player.Where().X();
        float const y = player.Where().Y();
        uint32 const siteId = mgr.SiteAt(catalog, player.GetMapId(), x, y);
        if (!siteId)
        {
            return;
        }
        ArchaeologySite const& site = *catalog.Site(siteId);
        ArchaeologySpot const& spot = site.spots[mgr.Sites().at(siteId).spot];
        Remove(player, mgr.tool);

        float const dx = spot.x - x;
        float const dy = spot.y - y;
        ArchaeologyRules::Survey const band = ArchaeologyRules::SurveyAt(std::sqrt(dx * dx + dy * dy),
                sGameConfig.getConfig(CONFIG_FLOAT_ARCHAEOLOGY_FIND_DISTANCE),
                sGameConfig.getConfig(CONFIG_FLOAT_ARCHAEOLOGY_GREEN_DISTANCE),
                sGameConfig.getConfig(CONFIG_FLOAT_ARCHAEOLOGY_YELLOW_DISTANCE));

        if (band == ArchaeologyRules::Survey::Find)
        {
            if (mgr.find && mgr.findSite == siteId && player.GetMap()->GetGameObject(mgr.find))
            {
                return;                                 // it shows already
            }
            Remove(player, mgr.find);
            mgr.find = Show(player, catalog.Branch(site.branch)->findEntry, spot.x, spot.y, spot.z, 0.0f,
                            sGameConfig.getConfig(CONFIG_UINT32_ARCHAEOLOGY_FIND_SECONDS));
            mgr.findSite = mgr.find ? siteId : 0;
            return;
        }

        uint32 entry = SURVEY_TOOL_RED;
        float cone = sGameConfig.getConfig(CONFIG_FLOAT_ARCHAEOLOGY_RED_TOOL_CONE);
        if (band != ArchaeologyRules::Survey::Red)
        {
            entry = band == ArchaeologyRules::Survey::Green ? SURVEY_TOOL_GREEN : SURVEY_TOOL_YELLOW;
            cone = sGameConfig.getConfig(CONFIG_FLOAT_ARCHAEOLOGY_TOOL_CONE);
        }
        float const facing = ArchaeologyRules::ToolFacing(std::atan2(dy, dx), cone * float(M_PI) / 180.0f, Roll);
        mgr.tool = Show(player, entry, x, y, player.Where().Z(), facing,
                        sGameConfig.getConfig(CONFIG_UINT32_ARCHAEOLOGY_TOOL_SECONDS));
    }

    void BoostFind(Player& player, Loot& loot)
    {
        int32 const percent = player.Auras().GetTotalAuraModifierByMiscValue(SPELL_AURA_MOD_CURRENCY_LOOT, CURRENCY_CATEGORY_ARCHAEOLOGY);
        for (LootItem& item : loot.items)
        {
            if (item.currency)
            {
                item.count = ArchaeologyRules::FragmentsWithBonus(item.count, percent);
            }
        }
    }

    void FindTaken(Player& player, ObjectGuid guid)
    {
        if (!player.m_archaeology || !guid || guid != player.m_archaeology->find)
        {
            return;
        }
        ArchaeologyMgr& mgr = *player.m_archaeology;
        uint32 const siteId = mgr.findSite;
        mgr.find.Clear();
        mgr.findSite = 0;

        if (GameObject const* object = player.GetMap()->GetGameObject(guid))
        {
            uint32 const* data = object->GetGOInfo()->raw.data;
            if (player.GetPureSkillValue(SKILL_ARCHAEOLOGY) < data[FIND_DATA_TRIVIAL_SKILL])
            {
                player.UpdateSkill(SKILL_ARCHAEOLOGY, 1);
            }

            uint32 const level = std::min(player.getLevel(), data[FIND_DATA_XP_LEVEL]);
            QuestXPLevel const* xp = sQuestXPLevelStore.LookupEntry(level);
            if (xp && data[FIND_DATA_XP_DIFFICULTY] < 10)
            {
                float const rate = sGameConfig.getConfig(CONFIG_FLOAT_RATE_XP_KILL);
                player.GiveXP(uint32(xp->Difficulty[data[FIND_DATA_XP_DIFFICULTY]] * rate), NULL, true);
            }
        }

        mgr.TakeFind(sArchaeologyStore.Catalog(), siteId, ChoiceFor(player), Roll);
        WriteFields(player);
    }

    bool IsCurrentProjectSpell(Player const& player, uint32 spell)
    {
        return player.m_archaeology && player.m_archaeology->IsCurrentProjectSpell(sArchaeologyStore.Catalog(), spell);
    }

    SpellCastResult CheckSolve(Player& player, ArchaeologyProject const& project, ResearchPayment const& payment)
    {
        ArchaeologyRules::Solve solve;
        solve.project = &project;
        solve.branch = sArchaeologyStore.Catalog().Branch(project.branch);
        solve.currentProject = MgrOf(player).CurrentProject(project.branch);
        solve.skill = player.GetPureSkillValue(SKILL_ARCHAEOLOGY);
        solve.payment = payment;
        solve.fragmentsHeld = player.GetCurrencyMgr().GetCount(solve.branch->currency) / PrecisionOf(solve.branch->currency);
        solve.keystonesHeld = solve.branch->keystoneItem ? player.GetInventoryMgr().GetItemCount(solve.branch->keystoneItem) : 0;
        return ArchaeologyRules::CheckSolve(solve);
    }

    void Solve(Player& player, ArchaeologyProject const& project, ResearchPayment const& payment)
    {
        if (CheckSolve(player, project, payment) != SPELL_CAST_OK)
        {
            return;
        }
        ArchaeologyCatalog const& catalog = sArchaeologyStore.Catalog();
        ArchaeologyBranch const& branch = *catalog.Branch(project.branch);
        if (payment.keystoneCount)
        {
            player.DestroyItemCount(branch.keystoneItem, payment.keystoneCount, true);
        }
        uint32 const needed = ArchaeologyRules::FragmentsNeeded(project, payment.keystoneCount);
        if (needed)
        {
            player.ModifyCurrencyCount(branch.currency, -int32(needed * PrecisionOf(branch.currency)), false, false, true);
        }

        ArchaeologyMgr& mgr = MgrOf(player);
        mgr.RecordSolve(catalog, project, uint32(WorldClock::NowUnixMs() / 1000), ChoiceFor(player), Roll);
        WriteFields(player);

        ArchaeologyMgr::History const& history = mgr.Solved().at(project.id);
        ResearchCompleteFact fact;
        fact.project = project.id;
        fact.count = history.count;
        fact.firstTime = history.firstTime;
        ReportSolve(player, fact);
        player.GetAchievementMgr().UpdateAchievementCriteria(ACHIEVEMENT_CRITERIA_TYPE_COMPLETE_RESEARCH, project.id);
    }

    uint32 CountSolved(Player const& player, int32 rarity, uint32 branch)
    {
        if (!player.m_archaeology)
        {
            return 0;
        }
        return ArchaeologyRules::CountSolved(sArchaeologyStore.Catalog(), player.m_archaeology->SolvedIds(), rarity, branch);
    }

    void ReportSolve(Player& player, ResearchCompleteFact const& fact)
    {
        ReportClientFact(player.m_clientSinks->researchComplete, fact);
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
