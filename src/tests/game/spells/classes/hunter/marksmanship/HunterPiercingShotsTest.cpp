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
#include "spells/classes/hunter/marksmanship/PiercingShots.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/OnProcHook.h"
#include "spells/hooks/PeriodicTickHook.h"
#include "support/SpellHandlerGolden.h"

#include <utility>

/**
 * @file HunterPiercingShotsTest.cpp
 * @brief Piercing Shots (spells/classes/hunter/marksmanship/PiercingShots.cpp): its rows and its tick.
 */

TEST(HunterPiercingShots_EachRankAndTheBleedHaveTheirRows)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Hunter::RegisterPiercingShots(registry), uint32(7));
    CHECK_EQ(registry.Count(), std::size_t(7));

    for (uint32 rank : { 53234u, 53237u, 53238u })
    {
        CHECK(SpellHandlerRegistry::Game().Find<CheckProcHook>(rank) != NULL);
        CHECK(SpellHandlerRegistry::Game().Find<OnProcHook>(rank) != NULL);
        CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(CheckProcHook::Key), rank)));
        CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(OnProcHook::Key), rank)));
    }
    CHECK(SpellHandlerRegistry::Game().Find<PeriodicTickHook>(63468) != NULL);
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(PeriodicTickHook::Key), uint32(63468))));
}

TEST(HunterPiercingShots_TheTickIsItsShareOfTheHitAndTheAbsorbedPart)
{
    CHECK_EQ(Hunter::PiercingShotsTick(18230, 11624, 30, 8), int32(1119));
    CHECK_EQ(Hunter::PiercingShotsTick(0, 4713, 30, 8), int32(176));   // a fully absorbed hit
    CHECK_EQ(Hunter::PiercingShotsTick(18230, 11624, 30, 0), int32(0));
    CHECK_EQ(Hunter::PiercingShotsTick(18230, 11624, 0, 8), int32(0));
}
