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

#ifndef MANGOS_H_POOLROLL
#define MANGOS_H_POOLROLL

#include <cstddef>

#include "data/world/PoolManager.h"

/**
 * @brief Which member of a pool comes up next: one of the free ones, by their chances.
 *
 * `explicitly` holds the chanced members of a pool with a limit of 1; `equal` holds every other member. The explicit
 * chances are read first against `explicitRoll` (0 to 100): a sum below 100 leaves the rest to the other list, and
 * with nothing there the roll answers nothing. In the other list a member weighs its chance, and those without one
 * share what the chances leave of 100, so a list without chances is even. `equalRoll` (0 to 1) picks among the free
 * members by weight; whatever is free can come up, so a pool keeps its number while it has a free member.
 *
 * @param isFree Whether a member can come up now.
 * @return The member, or NULL.
 */
template<typename Free>
PoolObject const* RollPoolMember(PoolObjectList const& explicitly, PoolObjectList const& equal, Free isFree,
                                 float explicitRoll, float equalRoll)
{
    for (PoolObject const& member : explicitly)
    {
        explicitRoll -= member.chance;
        if (explicitRoll < 0 && isFree(member))
        {
            return &member;
        }
    }

    float chanced = 0.0f;
    size_t unchanced = 0;
    for (PoolObject const& member : equal)
    {
        chanced += member.chance;
        unchanced += member.chance ? 0 : 1;
    }
    float const share = unchanced && chanced < 100.0f ? (100.0f - chanced) / unchanced : 0.0f;

    float total = 0.0f;
    size_t freeCount = 0;
    for (PoolObject const& member : equal)
    {
        if (isFree(member))
        {
            total += member.chance ? member.chance : share;
            ++freeCount;
        }
    }
    if (!freeCount)
    {
        return NULL;
    }

    // only members whose share is nothing are left: they are even among themselves
    bool const even = total <= 0.0f;
    float left = equalRoll * (even ? float(freeCount) : total);
    PoolObject const* last = NULL;
    for (PoolObject const& member : equal)
    {
        if (isFree(member))
        {
            last = &member;
            left -= even ? 1.0f : (member.chance ? member.chance : share);
            if (left < 0)
            {
                break;
            }
        }
    }
    return last;
}

#endif
