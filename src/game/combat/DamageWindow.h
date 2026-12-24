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

#ifndef MANGOSSERVER_COMBAT_DAMAGEWINDOW_H
#define MANGOSSERVER_COMBAT_DAMAGEWINDOW_H

#include "Platform/Define.h"

#include <deque>
#include <utility>

namespace Combat
{
    /// The damage a unit took over a short span: entries older than `keepMs` are dropped as new ones come.
    class DamageWindow
    {
        public:
            explicit DamageWindow(uint32 keepMs) : m_keepMs(keepMs) {}

            /// Records `amount` taken at `nowMs` (the world's millisecond clock).
            void Add(uint32 nowMs, uint32 amount);
            /// The sum of the entries at most `windowMs` old at `nowMs`; right across the clock's wrap, held to the
            /// largest uint32.
            uint32 Sum(uint32 nowMs, uint32 windowMs) const;

        private:
            uint32 m_keepMs;
            std::deque<std::pair<uint32, uint32> > m_entries;   ///< (time, amount), oldest first
    };
}

#endif
