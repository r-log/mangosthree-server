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

#ifndef MANGOS_H_ARCHAEOLOGYSTORE
#define MANGOS_H_ARCHAEOLOGYSTORE

#include "Platform/Define.h"
#include "Utilities/Singleton.h"

#include <map>
#include <vector>

struct ArchaeologyDigSiteRow;
struct ArchaeologyFindRow;

/// A corner of a dig site's outline, in map coordinates.
struct ArchaeologyPoint
{
    float x = 0.0f;
    float y = 0.0f;
};

/// A place a find can lie.
struct ArchaeologySpot
{
    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;
};

struct ArchaeologySite
{
    uint32 id = 0;
    uint32 mapId = 0;
    uint32 branch = 0;
    uint32 skill = 0;                           ///< Archaeology it takes to be given the site
    uint32 level = 0;                           ///< character level it takes
    std::vector<ArchaeologyPoint> outline;
    std::vector<ArchaeologySpot> spots;
};

struct ArchaeologyBranch
{
    uint32 id = 0;
    uint32 currency = 0;                        ///< its fragments
    uint32 keystoneItem = 0;                    ///< 0 when the race has none
    uint32 findEntry = 0;                       ///< the chest a find of the race is
    uint8 slot = 0;                             ///< where its project stands in the player's fields
};

struct ArchaeologyProject
{
    uint32 id = 0;
    uint32 branch = 0;
    bool rare = false;
    uint32 spell = 0;                           ///< the solve cast, which makes the artifact
    uint32 sockets = 0;
    uint32 fragments = 0;
    uint32 minSkill = 0;                        ///< a rare is offered from this skill on
};

/// What Archaeology is made of: the client's races, artifacts and dig sites with the world's find spots.
struct ArchaeologyCatalog
{
    std::map<uint32, ArchaeologyBranch> branches;
    std::map<uint32, ArchaeologyProject> projects;
    std::map<uint32, ArchaeologySite> sites;
    std::map<uint32, uint32> projectBySpell;

    void AddProject(ArchaeologyProject const& project);
    ArchaeologyBranch const* Branch(uint32 id) const;
    ArchaeologyProject const* Project(uint32 id) const;
    ArchaeologyProject const* ProjectOfSpell(uint32 spell) const;
    ArchaeologySite const* Site(uint32 id) const;
};

/// The catalog of the running server, loaded once at startup.
class ArchaeologyStore
{
    public:
        /// Reads the client tables and `archaeology_digsite` and `archaeology_find`, reporting the rows
        /// that do not fit the client's tables and leaving them out.
        void LoadFromDB();

        ArchaeologyCatalog const& Catalog() const { return m_catalog; }

    private:
        void LoadClientTables();
        void AddSites(std::vector<ArchaeologyDigSiteRow> const& sites, std::vector<ArchaeologyFindRow> const& finds);

        ArchaeologyCatalog m_catalog;
};

#define sArchaeologyStore MaNGOS::Singleton<ArchaeologyStore>::Instance()

#endif
