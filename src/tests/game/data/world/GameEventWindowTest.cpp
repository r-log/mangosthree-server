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

#include "support/TestHarness.h"
#include "data/world/GameEventWindow.h"
#include "Common/TimeConstants.h"

#include <cstdlib>
#include <string>

namespace
{
    /// A UTC date and time of the calendar as a timestamp.
    time_t Utc(int year, int month, int day, int hour = 0, int minute = 0)
    {
        year -= month <= 2 ? 1 : 0;
        int const dayOfYear = (153 * (month + (month > 2 ? -3 : 9)) + 2) / 5 + day - 1;
        int64 const days = int64(year) * 365 + year / 4 - year / 100 + year / 400 + dayOfYear - 719468;
        return time_t(days * DAY + hour * HOUR + minute * MINUTE);
    }

    int32 UtcZone(time_t) { return 0; }

    /// Central Europe, 2025 to 2027: summer time from the last Sunday of March to that of October, at 01:00 UTC.
    int32 EuropeZone(time_t time)
    {
        bool const summer = (time >= Utc(2025, 3, 30, 1) && time < Utc(2025, 10, 26, 1)) ||
                            (time >= Utc(2026, 3, 29, 1) && time < Utc(2026, 10, 25, 1)) ||
                            (time >= Utc(2027, 3, 28, 1) && time < Utc(2027, 10, 31, 1));
        return (summer ? 2 : 1) * HOUR;
    }

    /// The US east coast, 2025 to 2027: from the second Sunday of March to the first of November, at 02:00 local.
    int32 AmericaZone(time_t time)
    {
        bool const summer = (time >= Utc(2025, 3, 9, 7) && time < Utc(2025, 11, 2, 6)) ||
                            (time >= Utc(2026, 3, 8, 7) && time < Utc(2026, 11, 1, 6)) ||
                            (time >= Utc(2027, 3, 14, 7) && time < Utc(2027, 11, 7, 6));
        return (summer ? -4 : -5) * HOUR;
    }

    time_t const kFar = Utc(2037, 1, 1);
    uint32 const kWeek = 10080;
    uint32 const kDay = 1440;

    bool Runs(time_t now, time_t start, uint32 occurence, uint32 length, GameEventWindow::Zone zone)
    {
        return GameEventWindow::At(now, start, kFar, occurence, length, zone).running;
    }

    /// How often the event begins to run between `from` and `to`, and for how many minutes it runs there.
    void Count(time_t from, time_t to, time_t start, uint32 occurence, uint32 length, GameEventWindow::Zone zone,
               uint32& begins, uint32& minutes)
    {
        begins = 0;
        minutes = 0;
        bool before = Runs(from, start, occurence, length, zone);
        for (time_t now = from + MINUTE; now <= to; now += MINUTE)
        {
            bool const running = Runs(now, start, occurence, length, zone);
            begins += running && !before ? 1 : 0;
            minutes += running ? 1 : 0;
            before = running;
        }
    }

    /// A weekly event of two hours from a winter Sunday, 14:00 local, holds at 14:00 local on `day`.
    void CheckWeekly(GameEventWindow::Zone zone, time_t start, time_t localTwoOClock)
    {
        CHECK(!Runs(localTwoOClock - MINUTE, start, kWeek, 120, zone));
        CHECK(Runs(localTwoOClock + MINUTE, start, kWeek, 120, zone));
        CHECK(Runs(localTwoOClock + 119 * MINUTE, start, kWeek, 120, zone));
        CHECK(!Runs(localTwoOClock + 121 * MINUTE, start, kWeek, 120, zone));
        GameEventWindow::State const state =
            GameEventWindow::At(localTwoOClock + MINUTE, start, kFar, kWeek, 120, zone);
        CHECK(state.start == localTwoOClock);
        CHECK(state.next == localTwoOClock + 2 * HOUR);
    }

    void SetZone(char const* value)
    {
#ifdef _WIN32
        _putenv_s("TZ", value ? value : "");
        _tzset();
        if (value)
        {
            // a zone named by TZ keeps the summer time shift of the system's zone, which is 0 where that has none (UTC)
            *__dstbias() = -int32(HOUR);
        }
#else
        value ? setenv("TZ", value, 1) : unsetenv("TZ");
        tzset();
#endif
    }
}

TEST(GameEventWindow_AWeeklyEventKeepsItsLocalTimeInCentralEurope)
{
    time_t const start = Utc(2026, 1, 4, 13);                               // 14:00 local
    CheckWeekly(EuropeZone, start, Utc(2026, 3, 22, 13));
    CheckWeekly(EuropeZone, start, Utc(2026, 3, 29, 12));                   // the clocks went forward that night
    CheckWeekly(EuropeZone, start, Utc(2026, 10, 18, 12));
    CheckWeekly(EuropeZone, start, Utc(2026, 10, 25, 13));                  // and back
}

TEST(GameEventWindow_AWeeklyEventKeepsItsLocalTimeInAmerica)
{
    time_t const start = Utc(2026, 1, 4, 19);                               // 14:00 local
    CheckWeekly(AmericaZone, start, Utc(2026, 3, 1, 19));
    CheckWeekly(AmericaZone, start, Utc(2026, 3, 8, 18));
    CheckWeekly(AmericaZone, start, Utc(2026, 10, 25, 18));
    CheckWeekly(AmericaZone, start, Utc(2026, 11, 1, 19));
}

TEST(GameEventWindow_WithoutAClockChangeTheStepIsElapsedTime)
{
    time_t const start = Utc(2026, 1, 4, 14);
    CheckWeekly(UtcZone, start, Utc(2026, 3, 29, 14));
    CheckWeekly(UtcZone, start, Utc(2026, 10, 25, 14));
    // a step that is no whole number of days is elapsed time in every zone
    GameEventWindow::State const state =
        GameEventWindow::At(start + 5000 * HOUR + MINUTE, start, kFar, 60, 30, EuropeZone);
    CHECK(state.running);
    CHECK(state.start == start + 5000 * HOUR);
    CHECK(state.next == start + 5000 * HOUR + 30 * MINUTE);
}

// Four daily events of six hours, from 00:00, 06:00, 12:00 and 18:00 local: one of them runs at every minute of the
// nights the clocks change.
TEST(GameEventWindow_EventsThatFollowEachOtherNeitherOverlapNorLeaveAGap)
{
    GameEventWindow::Zone const zones[] = { EuropeZone, AmericaZone };
    time_t const nights[2][2] = { { Utc(2026, 3, 28, 12), Utc(2026, 10, 24, 12) },
                                  { Utc(2026, 3, 7, 12), Utc(2026, 10, 31, 12) } };
    for (int z = 0; z < 2; ++z)
    {
        for (time_t const night : nights[z])
        {
            uint32 wrong = 0;
            for (time_t now = night + 30; now < night + 30 + 2 * DAY; now += MINUTE)
            {
                uint32 running = 0;
                for (int quarter = 0; quarter < 4; ++quarter)
                {
                    time_t const local = Utc(2026, 1, 1, 6 * quarter);
                    time_t const start = local - zones[z](local);
                    running += Runs(now, start, kDay, 360, zones[z]) ? 1 : 0;
                }
                wrong += running == 1 ? 0 : 1;
            }
            CHECK(wrong == 0);
        }
    }
}

// A daily event of an hour from 02:30 local: 02:30 does not exist on the spring night and exists twice in autumn.
TEST(GameEventWindow_AStartTheClocksSkipOrRepeatIsOneStart)
{
    time_t const start = Utc(2026, 1, 1, 1, 30);                            // 02:30 in Central Europe
    uint32 begins = 0, minutes = 0;
    Count(Utc(2026, 3, 28, 12), Utc(2026, 3, 29, 12), start, kDay, 60, EuropeZone, begins, minutes);
    CHECK(begins == 1);
    CHECK(minutes >= 29 && minutes <= 30);                                  // from the jump to 03:30
    Count(Utc(2026, 10, 24, 12), Utc(2026, 10, 25, 12), start, kDay, 60, EuropeZone, begins, minutes);
    CHECK(begins == 1);
    CHECK(minutes >= 119 && minutes <= 120);                                // from the first 02:30 to 03:30

    // wholly within the skipped hour, and wholly within the repeated one
    time_t const early = Utc(2026, 1, 1, 1, 10);                            // 02:10
    Count(Utc(2026, 3, 28, 12), Utc(2026, 3, 29, 12), early, kDay, 30, EuropeZone, begins, minutes);
    CHECK(begins == 1);
    CHECK(minutes >= 29 && minutes <= 30);
    Count(Utc(2026, 10, 24, 12), Utc(2026, 10, 25, 12), early, kDay, 30, EuropeZone, begins, minutes);
    CHECK(begins == 1);
    CHECK(minutes >= 29 && minutes <= 30);
}

TEST(GameEventWindow_AYearlyEventKeepsItsLocalTime)
{
    time_t const start = Utc(2025, 6, 1, 8);                                // 10:00 local, in summer time
    CHECK(Runs(Utc(2026, 6, 1, 8, 1), start, 525600, 60, EuropeZone));
    CHECK(!Runs(Utc(2026, 6, 1, 7, 59), start, 525600, 60, EuropeZone));

    time_t const winter = Utc(2025, 3, 29, 9);                              // 10:00 local, the day before the change
    CHECK(Runs(Utc(2026, 3, 29, 8, 1), winter, 525600, 60, EuropeZone));    // 365 days on, the clocks have changed
    CHECK(!Runs(Utc(2026, 3, 29, 9, 1), winter, 525600, 60, EuropeZone));
}

TEST(GameEventWindow_BeforeTheStartAndAfterTheEnd)
{
    time_t const start = Utc(2026, 5, 1, 12);
    time_t const end = start + 3 * DAY + HOUR;

    GameEventWindow::State state = GameEventWindow::At(start - DAY, start, end, kDay, 120, EuropeZone);
    CHECK(!state.running);
    CHECK(state.start == start);
    CHECK(state.next == start);

    state = GameEventWindow::At(start + 3 * DAY + MINUTE, start, end, kDay, 120, EuropeZone);
    CHECK(state.running);
    CHECK(state.next == end);                                               // the end cuts the window

    state = GameEventWindow::At(end + DAY, start, end, kDay, 120, EuropeZone);
    CHECK(!state.running);
    CHECK(state.next == 0);
}

// Ending an event now: its first window then ends at this moment, over a clock change too.
TEST(GameEventWindow_AStartThatEndsNow)
{
    time_t const now = Utc(2026, 4, 2, 9);
    time_t const start = GameEventWindow::StartEndingAt(now, kWeek, 8 * kDay, EuropeZone);
    CHECK(start == Utc(2026, 3, 25, 10));                                   // 11:00 local, as `now` is
    CHECK(!Runs(now, start, 525600, 8 * kDay, EuropeZone));
    CHECK(Runs(now - MINUTE, start, 525600, 8 * kDay, EuropeZone));
    CHECK(GameEventWindow::StartEndingAt(now, 100, 50, EuropeZone) == now - 50 * MINUTE);
}

// The server's own zone is the process's: US Pacific time, which both platforms can name.
TEST(GameEventWindow_TheServersZone)
{
    char const* const before = std::getenv("TZ");
    std::string const kept = before ? before : "";
#ifdef _WIN32
    SetZone("PST8PDT");
#else
    SetZone("PST8PDT,M3.2.0,M11.1.0");
#endif
    int32 const winter = GameEventWindow::ServerZone(Utc(2026, 1, 15, 12));
    int32 const summer = GameEventWindow::ServerZone(Utc(2026, 7, 15, 12));
    time_t const start = Utc(2026, 1, 4, 22);                               // 14:00 local
    bool const held = GameEventWindow::At(Utc(2026, 7, 5, 21, 1), start, kFar, kWeek, 120).running;
    SetZone(before ? kept.c_str() : NULL);

    CHECK(winter == -8 * HOUR);
    CHECK(summer == -7 * HOUR);
    CHECK(held);
}
