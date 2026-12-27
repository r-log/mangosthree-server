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

#ifndef MANGOSSERVER_COMBAT_TEMPORARYTHREAT_H
#define MANGOSSERVER_COMBAT_TEMPORARYTHREAT_H

#include "Platform/Define.h"
#include "Utilities/ObjectGuid.h"

#include <vector>

/**
 * @file TemporaryThreat.h
 * @brief Threat a unit holds for a time only.
 *
 * A redirect with a fade time (Misdirection, Tricks of the Trade) moves threat to a friend for that long. Each moved
 * part is counted on the creature's threat list and here, with the time it has left; the creature's ThreatManager
 * takes a part off the friend's reference when its time is over. A part names its holder by guid alone, so it may
 * outlive the holder, the unit that moved the threat and their stay on the map.
 */

namespace Combat
{
    /// Threat a unit holds for a time only: what was moved to it, and how long each part stays.
    class TemporaryThreat
    {
        public:
            struct Part
            {
                ObjectGuid holder;
                float amount;
                uint32 leftMs;
            };

            /// Adds `amount` for `holder` for `ms`; it joins the holder's last part when that has the same time left.
            void Add(ObjectGuid const& holder, float amount, uint32 ms);
            /// A change of the holder's threat by `percent` takes its share of the holder's parts; -100 or less takes
            /// them all.
            void Scale(ObjectGuid const& holder, int32 percent);
            /// Drops the holder's parts: it left the threat list.
            void Forget(ObjectGuid const& holder);
            /// Drops every part: the list was cleared.
            void Clear() { m_parts.clear(); }
            bool Empty() const { return m_parts.empty(); }
            /// Lets `diff` milliseconds pass and takes out, in the order they were added, the parts whose time is over.
            std::vector<Part> Pass(uint32 diff);

        private:
            std::vector<Part> m_parts;
    };
}

#endif
