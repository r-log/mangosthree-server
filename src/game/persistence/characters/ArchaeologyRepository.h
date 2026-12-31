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

#ifndef MANGOS_H_ARCHAEOLOGYREPOSITORY
#define MANGOS_H_ARCHAEOLOGYREPOSITORY

#include "Platform/Define.h"
#include "ArchaeologyRows.h"

class SqlQueryHolder;

/// A character's saved Archaeology: `character_archaeology_site`, `character_archaeology_project`
/// and `character_archaeology_history`.
namespace ArchaeologyRepository
{
    /// Reads the three login holder slots: sites (site, finds, spot), projects (branch, project)
    /// and history (project, count, first_time).
    ArchaeologyRows ReadHolder(SqlQueryHolder* holder, size_t sites, size_t projects, size_t history);

    /// Writes the owner's changed rows and deletes the gone ones, queued.
    void Save(uint32 ownerGuidLow, ArchaeologyChanges const& changes);
}

#endif
