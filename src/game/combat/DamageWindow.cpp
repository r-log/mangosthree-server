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

#include "combat/DamageWindow.h"

#include <algorithm>
#include <limits>
#include <utility>

void Combat::DamageWindow::Add(uint32 nowMs, uint32 amount)
{
    // unsigned differences stay right when the 32-bit clock wraps
    while (!m_entries.empty() && uint32(nowMs - m_entries.front().first) > m_keepMs)
    {
        m_entries.pop_front();
    }
    m_entries.push_back(std::make_pair(nowMs, amount));
}

uint32 Combat::DamageWindow::Sum(uint32 nowMs, uint32 windowMs) const
{
    uint64 sum = 0;
    for (std::pair<uint32, uint32> const& entry : m_entries)
    {
        if (uint32(nowMs - entry.first) <= windowMs)
        {
            sum += entry.second;
        }
    }
    return uint32(std::min<uint64>(sum, std::numeric_limits<uint32>::max()));
}
