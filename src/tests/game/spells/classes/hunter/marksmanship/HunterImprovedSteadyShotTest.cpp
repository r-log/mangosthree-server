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
#include "spells/classes/hunter/marksmanship/ImprovedSteadyShot.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/hooks/CheckProcHook.h"
#include "support/SpellHandlerGolden.h"

#include <utility>

/**
 * @file HunterImprovedSteadyShotTest.cpp
 * @brief Improved Steady Shot (spells/classes/hunter/marksmanship/ImprovedSteadyShot.cpp): the rows and the count of
 * Steady Shots in a row. Which spell breaks a pair asks the client's spell stores: scenario 2717 reads it.
 */

TEST(HunterImprovedSteadyShot_TheTalentAndItsBuffHaveTheirRows)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Hunter::RegisterImprovedSteadyShot(registry), uint32(4));
    CHECK_EQ(registry.Count(), std::size_t(4));

    for (uint32 spell : { 53220u, 53221u, 53222u, 53224u })
    {
        CHECK(SpellHandlerRegistry::Game().Find<CheckProcHook>(spell) != NULL);
        CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(CheckProcHook::Key), spell)));
    }
}

TEST(HunterImprovedSteadyShot_TheSecondSteadyShotInARowEndsThePair)
{
    Hunter::SteadyPair pair = Hunter::SteadyPairAfter(0, true);
    CHECK_EQ(pair.count, int32(1));
    CHECK(!pair.complete);

    pair = Hunter::SteadyPairAfter(1, true);
    CHECK_EQ(pair.count, int32(0));                     // the pair is spent
    CHECK(pair.complete);

    pair = Hunter::SteadyPairAfter(1, false);
    CHECK_EQ(pair.count, int32(0));
    CHECK(!pair.complete);
}
