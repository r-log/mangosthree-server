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

#ifndef MANGOS_H_SKILLRANKRULES
#define MANGOS_H_SKILLRANKRULES

#include "Platform/Define.h"
#include "data/dbc/SharedDefines.h"

#include <algorithm>
#include <set>
#include <utility>

/// The skill values at which a skill line teaches spells by itself (the SkillLineAbility rows
/// learned on reaching a skill), so that a skill-up only looks for spells when it crosses one.
class SkillAutoLearnStore
{
    public:
        void Clear() { m_ranks.clear(); }
        void Add(uint32 skillLine, uint32 rank) { m_ranks.insert(std::make_pair(skillLine, rank)); }

        /// Whether a rise of `skillLine` from `oldValue` to `newValue` reaches one of its values.
        bool Crosses(uint32 skillLine, uint32 oldValue, uint32 newValue) const
        {
            auto const next = m_ranks.upper_bound(std::make_pair(skillLine, oldValue));
            return next != m_ranks.end() && next->first == skillLine && next->second <= newValue;
        }

    private:
        std::set<std::pair<uint32, uint32> > m_ranks;       ///< (skill line, skill value)
};

/**
 * The character level a trainer asks for rank `rank` (1 is Apprentice) of a profession of
 * `skillLine`. Cooking asks one for its first rank only, First Aid none up to Expert.
 */
inline uint32 ProfessionRankMinLevel(uint32 skillLine, uint32 rank)
{
    // gathering, crafting, fishing
    static uint32 const levels[8][3] =
    {
        {  0,  5,  5 },
        {  0,  5,  5 },
        {  0, 10, 10 },
        { 10, 20, 10 },
        { 25, 35, 10 },
        { 40, 50, 10 },
        { 55, 65, 10 },
        { 75, 75, 10 },
    };

    if (rank >= 8)
    {
        return 0;
    }

    switch (skillLine)
    {
        case SKILL_FISHING:
            return levels[rank][2];
        case SKILL_HERBALISM:
        case SKILL_MINING:
        case SKILL_SKINNING:
            return levels[rank][0];
        case SKILL_ARCHAEOLOGY:                             // no rank is taught below level 20
            return std::max<uint32>(20, levels[rank][1]);
        case SKILL_COOKING:
            return rank > 1 ? 0 : levels[rank][1];
        case SKILL_FIRST_AID:
            return rank > 3 ? levels[rank][1] : 0;
        default:
            return levels[rank][1];
    }
}

#endif
