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

/// Tests of rogue/subtlety/StealthWindows.cpp, Stealth.cpp and Vanish.cpp: what a window does at a stealth aura's
/// coming and going, and the rows the three files register. What a rogue sees of it is the harness scenarios' to
/// prove.

#include "support/TestHarness.h"
#include "support/SpellHandlerGolden.h"
#include "spells/classes/rogue/Rogue.h"
#include "spells/classes/rogue/subtlety/Stealth.h"
#include "spells/classes/rogue/subtlety/StealthWindows.h"
#include "spells/classes/rogue/subtlety/Vanish.h"
#include "spells/handlers/SpellHandlerRegistry.h"

#include <cstddef>
#include <utility>

TEST(RogueStealthWindows_AWindowStartsRunsOnAndFadesByWhatIsStealthAndWhatTheBuffHasLeft)
{
    using Rogue::StealthWindow;
    using Rogue::WindowStep;
    struct Case
    {
        bool talent;
        bool begins;
        bool stealthLeft;
        int32 buffLeftMs;
        WindowStep step;
    };
    Case const cases[] =
    {
        // no talent: nothing, whatever happens
        { false, true, true, 0, WindowStep::None },
        { false, false, false, -1, WindowStep::None },
        // stealth comes: no buff or one that counts down starts anew, an endless one runs on
        { true, true, true, 0, WindowStep::Start },
        { true, true, true, 4000, WindowStep::Start },
        { true, true, true, -1, WindowStep::Keep },
        // a stealth aura goes while another stays: the buff runs on
        { true, false, true, -1, WindowStep::Keep },
        // the last one goes
        { true, false, false, -1, WindowStep::Fade },
        { true, false, false, 0, WindowStep::Fade },
    };
    for (Case const& c : cases)
    {
        CHECK_EQ(int(StealthWindow(c.talent, c.begins, c.stealthLeft, c.buffLeftMs)), int(c.step));
    }
}

TEST(RogueStealthWindows_TheThreeFilesHoldTheirRowsInTheGame)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Rogue::RegisterVanish(registry), uint32(5));
    CHECK_EQ(Rogue::RegisterStealth(registry), uint32(4));
    CHECK_EQ(Rogue::RegisterStealthWindows(registry), uint32(4));
    CHECK_EQ(registry.Count(), std::size_t(13));
    for (std::pair<uint32, uint32> const& key : registry.Keys())
    {
        CHECK(SpellHandlerGolden::Holds(key));
    }
}
