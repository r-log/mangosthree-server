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

/// @file ArchaeologyMgr.cpp
/// @brief A character's dig sites, projects and solved artifacts.

#include "ArchaeologyMgr.h"

#include <set>

void ArchaeologyMgr::Load(ArchaeologyCatalog const& catalog, ArchaeologyRows const& rows)
{
    m_sites.clear();
    m_projects.clear();
    m_history.clear();
    m_changedSites.clear();
    m_changedProjects.clear();
    m_changedHistory.clear();

    for (ArchaeologySiteRow const& row : rows.sites)
    {
        ArchaeologySite const* site = catalog.Site(row.site);
        if (!site || row.finds >= ArchaeologyRules::FINDS_PER_SITE)
        {
            m_changedSites.insert(row.site);
            continue;
        }
        Site& held = m_sites[row.site];
        held.finds = row.finds;
        held.spot = row.spot < site->spots.size() ? row.spot : 0;
    }

    for (ArchaeologyProjectRow const& row : rows.projects)
    {
        ArchaeologyProject const* project = catalog.Project(row.project);
        if (!project || project->branch != row.branch)
        {
            m_changedProjects.insert(row.branch);
            continue;
        }
        m_projects[row.branch] = row.project;
    }

    for (ArchaeologyHistoryRow const& row : rows.history)
    {
        History& history = m_history[row.project];
        history.count = row.count;
        history.firstTime = row.firstTime;
    }
}

ArchaeologyChanges ArchaeologyMgr::TakeChanges()
{
    ArchaeologyChanges changes;
    for (uint32 id : m_changedSites)
    {
        auto const itr = m_sites.find(id);
        if (itr == m_sites.end())
        {
            changes.goneSites.push_back(uint16(id));
        }
        else
        {
            changes.written.sites.push_back({ uint16(id), itr->second.finds, itr->second.spot });
        }
    }
    for (uint32 branch : m_changedProjects)
    {
        auto const itr = m_projects.find(branch);
        if (itr == m_projects.end())
        {
            changes.goneProjects.push_back(uint8(branch));
        }
        else
        {
            changes.written.projects.push_back({ uint8(branch), uint16(itr->second) });
        }
    }
    for (uint32 project : m_changedHistory)
    {
        History const& history = m_history[project];
        changes.written.history.push_back({ uint16(project), history.count, history.firstTime });
    }

    m_changedSites.clear();
    m_changedProjects.clear();
    m_changedHistory.clear();
    return changes;
}

std::set<uint32> ArchaeologyMgr::SolvedIds() const
{
    std::set<uint32> ids;
    for (auto const& [id, history] : m_history)
    {
        ids.insert(id);
    }
    return ids;
}

void ArchaeologyMgr::NewProject(ArchaeologyCatalog const& catalog, uint32 branch, Choice const& choice,
                                ArchaeologyRules::Roll const& roll)
{
    uint32 const next = ArchaeologyRules::PickProject(catalog, branch, choice.skill, SolvedIds(), choice.rareChance, roll);
    if (next)
    {
        m_projects[branch] = next;
    }
    else
    {
        m_projects.erase(branch);
    }
    m_changedProjects.insert(branch);
}

bool ArchaeologyMgr::AddSite(ArchaeologyCatalog const& catalog, uint32 mapId, uint32 emptied, Choice const& choice,
                             ArchaeologyRules::Roll const& roll)
{
    ArchaeologyRules::SiteChoice wanted;
    wanted.mapId = mapId;
    wanted.skill = choice.skill;
    wanted.level = choice.level;
    wanted.doneRaceWeight = choice.doneRaceWeight;
    for (auto const& [id, held] : m_sites)
    {
        wanted.excluded.insert(id);
    }
    if (emptied)
    {
        wanted.excluded.insert(emptied);
    }

    uint32 const id = ArchaeologyRules::PickSite(catalog, wanted, SolvedIds(), roll);
    if (!id)
    {
        return false;
    }
    Site& site = m_sites[id];
    site.finds = 0;
    site.spot = uint8(roll(0, uint32(catalog.Site(id)->spots.size()) - 1));
    m_changedSites.insert(id);
    return true;
}

bool ArchaeologyMgr::Fill(ArchaeologyCatalog const& catalog, Choice const& choice, ArchaeologyRules::Roll const& roll)
{
    bool added = false;
    for (auto const& [id, branch] : catalog.branches)
    {
        if (!m_projects.count(id))
        {
            NewProject(catalog, id, choice, roll);
            added = added || m_projects.count(id) != 0;
        }
    }

    for (uint32 mapId : ArchaeologyRules::CONTINENTS)
    {
        uint32 held = 0;
        for (auto const& [id, site] : m_sites)
        {
            ArchaeologySite const* data = catalog.Site(id);
            held += data && data->mapId == mapId ? 1 : 0;
        }
        for (; held < ArchaeologyRules::SITES_PER_CONTINENT && AddSite(catalog, mapId, 0, choice, roll); ++held)
        {
            added = true;
        }
    }
    return added;
}

void ArchaeologyMgr::Clear()
{
    for (auto const& [id, site] : m_sites)
    {
        m_changedSites.insert(id);
    }
    for (auto const& [branch, project] : m_projects)
    {
        m_changedProjects.insert(branch);
    }
    m_sites.clear();
    m_projects.clear();
}

uint32 ArchaeologyMgr::SiteAt(ArchaeologyCatalog const& catalog, uint32 mapId, float x, float y) const
{
    for (auto const& [id, held] : m_sites)
    {
        ArchaeologySite const* site = catalog.Site(id);
        if (site && site->mapId == mapId && ArchaeologyRules::InOutline(site->outline, x, y))
        {
            return id;
        }
    }
    return 0;
}

void ArchaeologyMgr::TakeFind(ArchaeologyCatalog const& catalog, uint32 siteId, Choice const& choice,
                              ArchaeologyRules::Roll const& roll)
{
    auto const itr = m_sites.find(siteId);
    ArchaeologySite const* site = catalog.Site(siteId);
    if (itr == m_sites.end() || !site)
    {
        return;
    }
    m_changedSites.insert(siteId);

    Site& held = itr->second;
    if (++held.finds >= ArchaeologyRules::FINDS_PER_SITE)
    {
        uint32 const mapId = site->mapId;
        m_sites.erase(itr);
        AddSite(catalog, mapId, siteId, choice, roll);
        return;
    }

    // another spot than the one just emptied, when the site has another
    uint32 const spots = uint32(site->spots.size());
    if (spots > 1)
    {
        uint32 const next = roll(0, spots - 2);
        held.spot = uint8(next >= held.spot ? next + 1 : next);
    }
}

void ArchaeologyMgr::RecordSolve(ArchaeologyCatalog const& catalog, ArchaeologyProject const& project, uint32 now,
                                 Choice const& choice, ArchaeologyRules::Roll const& roll)
{
    History& history = m_history[project.id];
    if (!history.count)
    {
        history.firstTime = now;
    }
    ++history.count;
    m_changedHistory.insert(project.id);
    NewProject(catalog, project.branch, choice, roll);
}

uint32 ArchaeologyMgr::CurrentProject(uint32 branch) const
{
    auto const itr = m_projects.find(branch);
    return itr == m_projects.end() ? 0 : itr->second;
}

bool ArchaeologyMgr::IsCurrentProjectSpell(ArchaeologyCatalog const& catalog, uint32 spell) const
{
    ArchaeologyProject const* project = catalog.ProjectOfSpell(spell);
    return project && CurrentProject(project->branch) == project->id;
}
