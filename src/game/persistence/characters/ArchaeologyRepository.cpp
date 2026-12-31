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

#include "ArchaeologyRepository.h"
#include "Database/DatabaseEnv.h"
#include "Database/SqlOperations.h"
#include "persistence/RowReader.h"

#include <vector>

namespace ArchaeologyRepository
{
    static ArchaeologySiteRow ReadSite(Field* fields)
    {
        ArchaeologySiteRow row;
        row.site = fields[0].GetUInt16();
        row.finds = fields[1].GetUInt8();
        row.spot = fields[2].GetUInt8();
        return row;
    }

    static ArchaeologyProjectRow ReadProject(Field* fields)
    {
        ArchaeologyProjectRow row;
        row.branch = fields[0].GetUInt8();
        row.project = fields[1].GetUInt16();
        return row;
    }

    static ArchaeologyHistoryRow ReadHistory(Field* fields)
    {
        ArchaeologyHistoryRow row;
        row.project = fields[0].GetUInt16();
        row.count = fields[1].GetUInt32();
        row.firstTime = fields[2].GetUInt32();
        return row;
    }

    ArchaeologyRows ReadHolder(SqlQueryHolder* holder, size_t sites, size_t projects, size_t history)
    {
        ArchaeologyRows rows;
        rows.sites = ReadRows<ArchaeologySiteRow>(holder->GetResult(sites), ReadSite);
        rows.projects = ReadRows<ArchaeologyProjectRow>(holder->GetResult(projects), ReadProject);
        rows.history = ReadRows<ArchaeologyHistoryRow>(holder->GetResult(history), ReadHistory);
        return rows;
    }

    void Save(uint32 ownerGuidLow, ArchaeologyChanges const& changes)
    {
        for (uint16 site : changes.goneSites)
        {
            CharacterDatabase.PExecute("DELETE FROM `character_archaeology_site` WHERE `guid` = '%u' AND `site` = '%u'", ownerGuidLow, site);
        }
        for (uint8 branch : changes.goneProjects)
        {
            CharacterDatabase.PExecute("DELETE FROM `character_archaeology_project` WHERE `guid` = '%u' AND `branch` = '%u'", ownerGuidLow, branch);
        }
        for (ArchaeologySiteRow const& row : changes.written.sites)
        {
            CharacterDatabase.PExecute("REPLACE INTO `character_archaeology_site` (`guid`, `site`, `finds`, `spot`) VALUES ('%u', '%u', '%u', '%u')", ownerGuidLow, row.site, row.finds, row.spot);
        }
        for (ArchaeologyProjectRow const& row : changes.written.projects)
        {
            CharacterDatabase.PExecute("REPLACE INTO `character_archaeology_project` (`guid`, `branch`, `project`) VALUES ('%u', '%u', '%u')", ownerGuidLow, row.branch, row.project);
        }
        for (ArchaeologyHistoryRow const& row : changes.written.history)
        {
            CharacterDatabase.PExecute("REPLACE INTO `character_archaeology_history` (`guid`, `project`, `count`, `first_time`) VALUES ('%u', '%u', '%u', '%u')", ownerGuidLow, row.project, row.count, row.firstTime);
        }
    }
}
