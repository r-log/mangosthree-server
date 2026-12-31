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

#include "GameEventWindow.h"
#include "Common/TimeConstants.h"
#include "Utilities/Util.h"

#include <algorithm>
#include <ctime>

namespace GameEventWindow
{
    namespace
    {
        /// Whether an event of this step keeps its local time: its step is a whole number of days.
        bool ByTheCalendar(uint32 occurence) { return occurence % (DAY / MINUTE) == 0; }

        /// The moment the local clock shows `wall` (local time counted as UTC is).
        time_t FromWall(int64 wall, Zone zone)
        {
            // the offsets a day before and a day after: a change of the clocks, if any, lies between them
            int64 const one = wall - zone(time_t(wall - DAY));
            int64 const other = wall - zone(time_t(wall + DAY));
            int64 early = std::min(one, other);
            int64 late = std::max(one, other);
            if (early + zone(time_t(early)) == wall)        // also the first of a time shown twice
            {
                return time_t(early);
            }
            if (late + zone(time_t(late)) == wall)
            {
                return time_t(late);
            }
            while (late - early > 1)                        // a skipped time: the moment of the jump
            {
                int64 const middle = early + (late - early) / 2;
                (middle + zone(time_t(middle)) < wall ? early : late) = middle;
            }
            return time_t(late);
        }
    }

    int32 ServerZone(time_t time)
    {
        std::tm const local = safe_localtime(time);
        // days since 1970 of the local date, the year taken from March so that a leap day ends it
        int64 const month = local.tm_mon + 1;
        int64 const year = local.tm_year + 1900 - (month <= 2 ? 1 : 0);
        int64 const dayOfYear = (153 * (month + (month > 2 ? -3 : 9)) + 2) / 5 + local.tm_mday - 1;
        int64 const days = year * 365 + year / 4 - year / 100 + year / 400 + dayOfYear - 719468;
        int64 const wall = days * DAY + local.tm_hour * HOUR + local.tm_min * MINUTE + local.tm_sec;
        return int32(wall - int64(time));
    }

    State At(time_t now, time_t start, time_t end, uint32 occurence, uint32 length, Zone zone)
    {
        int64 const step = int64(occurence) * MINUTE;
        int64 const span = int64(length) * MINUTE;
        State state = { start, false, now < start ? start : 0 };
        if (!step || now < start || now > end)              // no window to work out outside the event's life
        {
            return state;
        }

        time_t windowEnd, following;
        if (!ByTheCalendar(occurence))
        {
            state.start = time_t(start + (now - start) / step * step);
            windowEnd = time_t(state.start + span);
            following = time_t(state.start + step);
        }
        else
        {
            int64 const wallStart = int64(start) + zone(start);
            auto const startOf = [&](int64 window)
            {
                return window ? FromWall(wallStart + window * step, zone) : start;
            };
            int64 window = std::max<int64>((int64(now) + zone(now) - wallStart) / step, 0);
            while (window && startOf(window) > now)
            {
                --window;
            }
            while (startOf(window + 1) <= now)
            {
                ++window;
            }
            state.start = startOf(window);
            following = startOf(window + 1);
            windowEnd = FromWall(wallStart + window * step + span, zone);
            if (windowEnd <= state.start)                   // the whole window was skipped, or began the second time
            {
                windowEnd = time_t(state.start + span);
            }
        }

        state.running = start < now && now < end && now < windowEnd;
        state.next = std::min(now < windowEnd ? windowEnd : following, end);
        return state;
    }

    time_t StartEndingAt(time_t end, uint32 occurence, uint32 length, Zone zone)
    {
        int64 const span = int64(length) * MINUTE;
        if (occurence && ByTheCalendar(occurence))
        {
            return FromWall(int64(end) + zone(end) - span, zone);
        }
        return time_t(end - span);
    }
}
