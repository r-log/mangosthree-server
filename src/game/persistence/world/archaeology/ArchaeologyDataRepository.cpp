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

#include "ArchaeologyDataRepository.h"
#include "Database/DatabaseEnv.h"
#include "persistence/RowReader.h"

#include <vector>

namespace ArchaeologyDataRepository
{
    static ArchaeologyDigSiteRow ReadDigSite(Field* fields)
    {
        ArchaeologyDigSiteRow row;
        row.site = fields[0].GetUInt32();
        row.branch = fields[1].GetUInt32();
        row.skill = fields[2].GetUInt32();
        row.level = fields[3].GetUInt32();
        return row;
    }

    static ArchaeologyFindRow ReadFind(Field* fields)
    {
        ArchaeologyFindRow row;
        row.site = fields[0].GetUInt32();
        row.spot = fields[1].GetUInt32();
        row.x = fields[2].GetFloat();
        row.y = fields[3].GetFloat();
        row.z = fields[4].GetFloat();
        return row;
    }

    std::vector<ArchaeologyDigSiteRow> QueryDigSites()
    {
        QueryResult* result = WorldDatabase.Query("SELECT `site`, `branch`, `skill`, `level` FROM `archaeology_digsite` ORDER BY `site`");
        return ReadRows<ArchaeologyDigSiteRow>(result, ReadDigSite);
    }

    std::vector<ArchaeologyFindRow> QueryFinds()
    {
        QueryResult* result = WorldDatabase.Query("SELECT `site`, `spot`, `position_x`, `position_y`, `position_z` FROM `archaeology_find` ORDER BY `site`, `spot`");
        return ReadRows<ArchaeologyFindRow>(result, ReadFind);
    }
}
