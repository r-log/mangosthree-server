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

/// @file ArchaeologyStore.cpp
/// @brief The Archaeology catalog: built at startup from the client tables and the world database.

#include "ArchaeologyStore.h"
#include "data/dbc/ResearchStores.h"
#include "persistence/world/archaeology/ArchaeologyDataRepository.h"
#include "Log/Log.h"
#include "Utilities/ProgressBar.h"

#include <map>
#include <vector>

namespace
{
    struct FindObject
    {
        uint32 branch;
        uint32 entry;
    };

    /// The chest of each race's finds. The client's tenth race is a test one with no chest.
    FindObject const FindObjects[] =
    {
        { 1, 204282 }, { 2, 207188 }, { 3, 206836 }, { 4, 203071 }, { 5, 203078 },
        { 6, 207187 }, { 7, 207190 }, { 8, 202655 }, { 27, 207189 },
    };

    struct RareSkill
    {
        uint32 project;
        uint32 skill;
    };

    /// The Archaeology a rare artifact is offered from. The client's tables do not carry it; the values
    /// are a guide's of January 2011, and of January 2012 for the turtle shell (628). The other five rares of
    /// the later patches have none recorded: they come to every archaeologist of their race.
    RareSkill const RareSkills[] =
    {
        { 106, 75 }, { 173, 150 }, { 175, 150 }, { 187, 225 }, { 189, 150 }, { 195, 450 }, { 205, 250 },
        { 207, 450 }, { 213, 150 }, { 237, 300 }, { 256, 300 }, { 258, 300 }, { 264, 375 }, { 295, 375 },
        { 297, 375 }, { 313, 150 }, { 315, 450 }, { 317, 450 }, { 319, 450 }, { 329, 525 }, { 349, 450 },
        { 351, 450 }, { 353, 450 }, { 355, 450 }, { 357, 450 }, { 359, 450 }, { 628, 450 },
    };

    uint32 RareSkillOf(uint32 project)
    {
        for (RareSkill const& rare : RareSkills)
        {
            if (rare.project == project)
            {
                return rare.skill;
            }
        }
        return 0;
    }
}

void ArchaeologyCatalog::AddProject(ArchaeologyProject const& project)
{
    projects[project.id] = project;
    projectBySpell[project.spell] = project.id;
}

ArchaeologyBranch const* ArchaeologyCatalog::Branch(uint32 id) const
{
    auto const itr = branches.find(id);
    return itr == branches.end() ? NULL : &itr->second;
}

ArchaeologyProject const* ArchaeologyCatalog::Project(uint32 id) const
{
    auto const itr = projects.find(id);
    return itr == projects.end() ? NULL : &itr->second;
}

ArchaeologyProject const* ArchaeologyCatalog::ProjectOfSpell(uint32 spell) const
{
    auto const itr = projectBySpell.find(spell);
    return itr == projectBySpell.end() ? NULL : Project(itr->second);
}

ArchaeologySite const* ArchaeologyCatalog::Site(uint32 id) const
{
    auto const itr = sites.find(id);
    return itr == sites.end() ? NULL : &itr->second;
}

void ArchaeologyStore::LoadFromDB()
{
    m_catalog = ArchaeologyCatalog();
    LoadClientTables();
    AddSites(ArchaeologyDataRepository::QueryDigSites(), ArchaeologyDataRepository::QueryFinds());

    sLog.outString(">> Loaded %u dig sites of %u races and %u artifacts", uint32(m_catalog.sites.size()),
                   uint32(m_catalog.branches.size()), uint32(m_catalog.projects.size()));
    sLog.outString();
}

void ArchaeologyStore::LoadClientTables()
{
    uint8 slot = 0;
    for (uint32 i = 0; i < sResearchBranchStore.GetNumRows(); ++i)
    {
        ResearchBranchEntry const* entry = sResearchBranchStore.LookupEntry(i);
        if (!entry)
        {
            continue;
        }
        for (FindObject const& object : FindObjects)
        {
            if (object.branch != entry->ID)
            {
                continue;
            }
            ArchaeologyBranch& branch = m_catalog.branches[entry->ID];
            branch.id = entry->ID;
            branch.currency = entry->currencyId;
            branch.keystoneItem = entry->keystoneItem;
            branch.findEntry = object.entry;
            branch.slot = slot++;
        }
    }

    for (uint32 i = 0; i < sResearchProjectStore.GetNumRows(); ++i)
    {
        ResearchProjectEntry const* entry = sResearchProjectStore.LookupEntry(i);
        if (!entry || !m_catalog.Branch(entry->branchId))
        {
            continue;
        }
        ArchaeologyProject project;
        project.id = entry->ID;
        project.branch = entry->branchId;
        project.rare = entry->rarity != 0;
        project.spell = entry->spellId;
        project.sockets = entry->sockets;
        project.fragments = entry->fragments;
        project.minSkill = project.rare ? RareSkillOf(entry->ID) : 0;
        m_catalog.AddProject(project);
    }
}

void ArchaeologyStore::AddSites(std::vector<ArchaeologyDigSiteRow> const& sites, std::vector<ArchaeologyFindRow> const& finds)
{
    std::map<uint32, std::vector<ArchaeologyPoint>> outlines;
    for (uint32 i = 0; i < sQuestPOIPointStore.GetNumRows(); ++i)
    {
        if (QuestPOIPointEntry const* point = sQuestPOIPointStore.LookupEntry(i))
        {
            outlines[point->blobId].push_back({ float(point->x), float(point->y) });
        }
    }

    std::map<uint32, std::vector<ArchaeologySpot>> spots;
    for (ArchaeologyFindRow const& row : finds)
    {
        std::vector<ArchaeologySpot>& list = spots[row.site];
        if (row.spot != list.size())
        {
            sLog.outErrorDb("Table `archaeology_find` has spot %u of site %u where spot %u is due.",
                            row.spot, row.site, uint32(list.size()));
            continue;
        }
        list.push_back({ row.x, row.y, row.z });
    }

    for (ArchaeologyDigSiteRow const& row : sites)
    {
        ResearchSiteEntry const* entry = sResearchSiteStore.LookupEntry(row.site);
        if (!entry || !m_catalog.Branch(row.branch))
        {
            sLog.outErrorDb("Table `archaeology_digsite` has site %u of race %u, unknown to the client.", row.site, row.branch);
            continue;
        }

        ArchaeologySite site;
        site.id = row.site;
        site.mapId = entry->mapId;
        site.branch = row.branch;
        site.skill = row.skill;
        site.level = row.level;
        site.outline = outlines[entry->blobId];
        site.spots = spots[row.site];
        if (site.outline.size() < 3 || site.spots.empty() || site.spots.size() > 255)
        {
            sLog.outErrorDb("Table `archaeology_digsite` has site %u with %u outline corners and %u find spots.",
                            row.site, uint32(site.outline.size()), uint32(site.spots.size()));
            continue;
        }
        m_catalog.sites[site.id] = site;
    }
}
