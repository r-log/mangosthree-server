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

#ifndef MANGOS_H_ARCHAEOLOGYROWS
#define MANGOS_H_ARCHAEOLOGYROWS

#include "Platform/Define.h"

#include <vector>

/// One dig site a character holds: the finds taken there and the spot of the present one.
struct ArchaeologySiteRow
{
    uint16 site = 0;
    uint8 finds = 0;
    uint8 spot = 0;
};

/// The project a character works on for one race.
struct ArchaeologyProjectRow
{
    uint8 branch = 0;
    uint16 project = 0;
};

/// One artifact a character has solved: how often and when first.
struct ArchaeologyHistoryRow
{
    uint16 project = 0;
    uint32 count = 0;
    uint32 firstTime = 0;
};

/// Everything saved of a character's Archaeology.
struct ArchaeologyRows
{
    std::vector<ArchaeologySiteRow> sites;
    std::vector<ArchaeologyProjectRow> projects;
    std::vector<ArchaeologyHistoryRow> history;
};

/// The rows a save writes: those new or changed, and the keys of those gone.
struct ArchaeologyChanges
{
    ArchaeologyRows written;
    std::vector<uint16> goneSites;
    std::vector<uint8> goneProjects;

    bool Empty() const
    {
        return written.sites.empty() && written.projects.empty() && written.history.empty() &&
               goneSites.empty() && goneProjects.empty();
    }
};

#endif
