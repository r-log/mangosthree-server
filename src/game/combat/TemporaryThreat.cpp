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

#include "combat/TemporaryThreat.h"

#include <algorithm>
#include <vector>

namespace Combat
{
    void TemporaryThreat::Add(ObjectGuid const& holder, float amount, uint32 ms)
    {
        for (std::vector<Part>::reverse_iterator itr = m_parts.rbegin(); itr != m_parts.rend(); ++itr)
        {
            if (itr->holder != holder)
            {
                continue;
            }
            if (itr->leftMs == ms)
            {
                itr->amount += amount;
                return;
            }
            break;
        }

        Part const part = { holder, amount, ms };
        m_parts.push_back(part);
    }

    void TemporaryThreat::Scale(ObjectGuid const& holder, int32 percent)
    {
        if (percent <= -100)
        {
            Forget(holder);
            return;
        }

        for (Part& part : m_parts)
        {
            if (part.holder == holder)
            {
                part.amount += part.amount * percent / 100.0f;
            }
        }
    }

    void TemporaryThreat::Forget(ObjectGuid const& holder)
    {
        m_parts.erase(std::remove_if(m_parts.begin(), m_parts.end(),
                                     [&holder](Part const& part) { return part.holder == holder; }),
                      m_parts.end());
    }

    std::vector<TemporaryThreat::Part> TemporaryThreat::Pass(uint32 diff)
    {
        std::vector<Part> over;
        std::vector<Part>::iterator kept = m_parts.begin();
        for (Part& part : m_parts)
        {
            if (part.leftMs <= diff)
            {
                over.push_back(part);
                continue;
            }
            part.leftMs -= diff;
            *kept++ = part;
        }
        m_parts.erase(kept, m_parts.end());
        return over;
    }
}
