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

#ifndef MANGOS_H_GAMEEVENTWINDOW
#define MANGOS_H_GAMEEVENTWINDOW

#include "Platform/Define.h"

#include <ctime>

/**
 * When a game event runs: its `start_time`, `end_time`, `occurence` and `length` read at a moment.
 *
 * An event that occurs every whole number of days keeps its local time over the change of the clocks: its windows
 * start on the calendar days that many days apart, at the start's local time, and end `length` later by the clock.
 * A local time the clocks skip stands for the moment they jump, one they show twice for the first of the two, so
 * no window starts twice or is lost and events that follow each other stay back to back. The one exception is a
 * window of an hour or less that lies wholly in the skipped hour: it runs after the jump, beside the next one. Every
 * other step is counted in elapsed time.
 */
namespace GameEventWindow
{
    /// How many seconds the local clock is ahead of UTC at `time`.
    typedef int32 (*Zone)(time_t time);

    /// The server's own time zone.
    int32 ServerZone(time_t time);

    struct State
    {
        time_t start;                                       ///< of the window holding the moment, at least the event's
        bool running;
        time_t next;                                        ///< when `running` may change next, 0 for never
    };

    /// The event at `now`; `occurence` and `length` are in minutes, `start` and `end` bound its whole life.
    State At(time_t now, time_t start, time_t end, uint32 occurence, uint32 length, Zone zone = ServerZone);

    /// The event start whose first window ends at `end`.
    time_t StartEndingAt(time_t end, uint32 occurence, uint32 length, Zone zone = ServerZone);
}

#endif
