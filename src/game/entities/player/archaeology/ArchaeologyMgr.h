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

#ifndef MANGOS_H_ARCHAEOLOGYMGR
#define MANGOS_H_ARCHAEOLOGYMGR

#include "Platform/Define.h"
#include "ArchaeologyRules.h"
#include "Utilities/ObjectGuid.h"
#include "persistence/characters/ArchaeologyRows.h"

#include <map>
#include <set>

/**
 * A character's Archaeology: the dig sites held, the project of each race, the solved artifacts and the
 * survey tool and find now out in the world. Loaded with the login's reads and saved with the character;
 * only rows that changed are written.
 */
class ArchaeologyMgr
{
    public:
        struct Site
        {
            uint8 finds = 0;
            uint8 spot = 0;
        };

        struct History
        {
            uint32 count = 0;
            uint32 firstTime = 0;
        };

        /// What the choices of new sites and projects depend on.
        struct Choice
        {
            uint32 skill = 0;
            uint32 level = 0;
            uint32 rareChance = 5;
            uint32 doneRaceWeight = 50;
        };

        /// Takes the saved rows in place of what is held; rows the catalog does not know go at the next save.
        void Load(ArchaeologyCatalog const& catalog, ArchaeologyRows const& rows);

        /// The rows changed since the last call.
        ArchaeologyChanges TakeChanges();

        /// Gives every race without a project one, and every continent its missing sites. False when
        /// nothing was added.
        bool Fill(ArchaeologyCatalog const& catalog, Choice const& choice, ArchaeologyRules::Roll const& roll);

        /// Forgets the sites and projects, for the skill is gone. The history stays.
        void Clear();

        /// The held site of the map whose outline the point is in, 0 when none.
        uint32 SiteAt(ArchaeologyCatalog const& catalog, uint32 mapId, float x, float y) const;

        /// The find at the site is taken: the next one lies at another spot, and the last of a site
        /// brings another site in its place.
        void TakeFind(ArchaeologyCatalog const& catalog, uint32 siteId, Choice const& choice,
                      ArchaeologyRules::Roll const& roll);

        /// Records the solve of a project and gives its race the next one.
        void RecordSolve(ArchaeologyCatalog const& catalog, ArchaeologyProject const& project, uint32 now,
                         Choice const& choice, ArchaeologyRules::Roll const& roll);

        std::map<uint32, Site> const& Sites() const { return m_sites; }
        std::map<uint32, uint32> const& Projects() const { return m_projects; }      ///< by race
        std::map<uint32, History> const& Solved() const { return m_history; }        ///< by project

        uint32 CurrentProject(uint32 branch) const;

        /// The artifacts solved at least once.
        std::set<uint32> SolvedIds() const;

        /// Whether the spell solves one of the current projects.
        bool IsCurrentProjectSpell(ArchaeologyCatalog const& catalog, uint32 spell) const;

        /// The survey tool out in the world, if any.
        ObjectGuid tool;
        /// The find out in the world and the site it belongs to; both empty when none.
        ObjectGuid find;
        uint32 findSite = 0;

    private:
        void NewProject(ArchaeologyCatalog const& catalog, uint32 branch, Choice const& choice,
                        ArchaeologyRules::Roll const& roll);
        bool AddSite(ArchaeologyCatalog const& catalog, uint32 mapId, uint32 emptied, Choice const& choice,
                     ArchaeologyRules::Roll const& roll);

        std::map<uint32, Site> m_sites;
        std::map<uint32, uint32> m_projects;
        std::map<uint32, History> m_history;
        std::set<uint32> m_changedSites;            ///< held or gone since the last save
        std::set<uint32> m_changedProjects;
        std::set<uint32> m_changedHistory;
};

#endif
