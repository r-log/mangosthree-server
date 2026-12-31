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

#ifndef MANGOS_H_RESEARCHSTORES
#define MANGOS_H_RESEARCHSTORES

#include "Platform/Define.h"
#include "DataStores/DBCStore.h"

// The client's Archaeology tables: the races (ResearchBranch), their artifacts (ResearchProject),
// the dig sites (ResearchSite) and the corners of a dig site's outline (QuestPOIPoint).

#if defined(__GNUC__)
#pragma pack(1)
#else
#pragma pack(push,1)
#endif

struct ResearchBranchEntry
{
    uint32 ID;                                              // 0
    // uint32 name;                                         // 1
    // uint32 field;                                        // 2
    uint32 currencyId;                                      // 3        its fragments
    // uint32 texture;                                      // 4
    uint32 keystoneItem;                                    // 5        0 when the race has none
};

struct ResearchProjectEntry
{
    uint32 ID;                                              // 0
    // uint32 name;                                         // 1
    // uint32 description;                                  // 2
    uint32 rarity;                                          // 3        0 common, 1 rare
    uint32 branchId;                                        // 4        ResearchBranch.dbc
    uint32 spellId;                                         // 5        the solve cast
    uint32 sockets;                                         // 6        keystones it takes
    // uint32 texture;                                      // 7
    uint32 fragments;                                       // 8        fragments to solve it
};

struct ResearchSiteEntry
{
    uint32 ID;                                              // 0
    uint32 mapId;                                           // 1
    uint32 blobId;                                          // 2        QuestPOIPoint.dbc
    // uint32 name;                                         // 3
    // uint32 icon;                                         // 4
};

struct QuestPOIPointEntry
{
    uint32 ID;                                              // 0        in outline order
    int32 x;                                                // 1
    int32 y;                                                // 2
    uint32 blobId;                                          // 3
};

#if defined(__GNUC__)
#pragma pack()
#else
#pragma pack(pop)
#endif

extern DBCStorage <ResearchBranchEntry> sResearchBranchStore;
extern DBCStorage <ResearchProjectEntry> sResearchProjectStore;
extern DBCStorage <ResearchSiteEntry> sResearchSiteStore;
extern DBCStorage <QuestPOIPointEntry> sQuestPOIPointStore;

#endif
