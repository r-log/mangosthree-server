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

#ifndef MANGOS_H_TALENTPREREQUISITES
#define MANGOS_H_TALENTPREREQUISITES

#include "data/dbc/DBCStructure.h"

#include <functional>

/// Whether every talent `talent` depends on (up to MAX_TALENT_PREREQ, Talent.dbc) is known at the rank it asks for.
/// `knownRank` answers the rank index a talent id is known at, -1 when it is not known.
inline bool HasTalentPrerequisites(TalentEntry const& talent, std::function<int32(uint32)> const& knownRank)
{
    for (uint32 i = 0; i < MAX_TALENT_PREREQ; ++i)
    {
        if (talent.PrereqTalent[i] && knownRank(talent.PrereqTalent[i]) < int32(talent.PrereqRank[i]))
        {
            return false;
        }
    }
    return true;
}

#endif
