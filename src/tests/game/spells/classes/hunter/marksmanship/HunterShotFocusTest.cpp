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
#include "spells/classes/hunter/marksmanship/ShotFocus.h"
#include "spells/classes/hunter/marksmanship/SteadyShot.h"
#include "spells/classes/hunter/survival/CobraShot.h"
#include "spells/data/tables/AuraRuleTables.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/hooks/HookKeys.h"
#include "spells/hooks/LaunchHook.h"
#include "support/SpellHandlerGolden.h"

#include <utility>

/**
 * @file HunterShotFocusTest.cpp
 * @brief The focus of Steady Shot and Cobra Shot (spells/classes/hunter/marksmanship/SteadyShot.cpp and
 * survival/CobraShot.cpp): the Termination rule and the two launch rows; the bonuses of marksmanship/ShotFocus.cpp
 * and the daze list they read.
 */

TEST(HunterShotFocus_TerminationAddsAtOrBelowItsHealthPercent)
{
    CHECK_EQ(Hunter::ShotFocus(9, 6, 25, 25), 15);
    CHECK_EQ(Hunter::ShotFocus(9, 3, 1, 25), 12);
    CHECK_EQ(Hunter::ShotFocus(9, 6, 26, 25), 9);
    CHECK_EQ(Hunter::ShotFocus(9, 0, 25, 25), 9);
}

TEST(HunterShotFocus_TheRowsAreTheTwoShotsLaunches)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Hunter::RegisterSteadyShot(registry), uint32(1));
    CHECK_EQ(Hunter::RegisterCobraShot(registry), uint32(1));
    CHECK_EQ(registry.Count(), std::size_t(2));
    for (uint32 spellId : { 56641u, 77767u })
    {
        CHECK(registry.Find<LaunchHook>(spellId) != NULL);
        CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(LaunchHook::Key), spellId)));
    }
}

TEST(HunterShotFocus_GlyphAddsOnADazedTargetAndTierThirteenDoubles)
{
    CHECK_EQ(Hunter::ShotFocus(9, 0, false), 9);
    CHECK_EQ(Hunter::ShotFocus(9, 2, false), 11);
    CHECK_EQ(Hunter::ShotFocus(9, 0, true), 18);
    CHECK_EQ(Hunter::ShotFocus(9, 2, true), 22);
    CHECK_EQ(Hunter::ShotFocus(15, 2, true), 34);
}

TEST(HunterShotFocus_TheBonusFileAddsNoRow)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Hunter::RegisterShotFocus(registry), uint32(0));
    CHECK_EQ(registry.Count(), std::size_t(0));
}

TEST(HunterShotFocus_DazesAreTheSlowsTheClientCallsDazes)
{
    CHECK(Spells::IsDaze(5116u));
    CHECK(Spells::IsDaze(35101u));
    CHECK(Spells::IsDaze(15571u));
    CHECK(!Spells::IsDaze(2974u));
    CHECK(!Spells::IsDaze(13810u));
    CHECK(!Spells::IsDaze(0u));
}
