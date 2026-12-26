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

/// Tests of deathknight/unholy/ScourgeStrike.cpp: the row of the weapon hit, the number of the Shadow part and the two
/// tables that keep the Shadow part from rolling avoidance and from starting procs.

#include "support/TestHarness.h"
#include "support/SpellHandlerGolden.h"
#include "spells/classes/deathknight/unholy/ScourgeStrike.h"
#include "spells/data/tables/DamageTables.h"
#include "spells/data/tables/ProcTables.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/hooks/AfterHitHook.h"

#include <cstddef>
#include <utility>

TEST(DeathKnightScourgeStrike_TheRowIsInTheGameAndTheGolden)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(DeathKnight::RegisterScourgeStrike(registry), uint32(1));
    CHECK_EQ(registry.Count(), std::size_t(1));
    CHECK(registry.Find<AfterHitHook>(55090) != NULL);
    CHECK(SpellHandlerRegistry::Game().Find<AfterHitHook>(55090) == registry.Find<AfterHitHook>(55090));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AfterHitHook::Key), uint32(55090))));
}

TEST(DeathKnightScourgeStrike_TheShadowPartIsAShareForEachDisease)
{
    // 806 with two diseases at 18 percent: 290; a Shadow bonus of 20 percent makes it 348.
    CHECK_EQ(DeathKnight::ScourgeStrikeShadow(806, 2, 18, 0, 0, 1.0f, 1.0f), int32(290));
    CHECK_EQ(DeathKnight::ScourgeStrikeShadow(806, 2, 18, 0, 0, 1.2f, 1.0f), int32(348));
    CHECK_EQ(DeathKnight::ScourgeStrikeShadow(1000, 1, 18, 0, 0, 1.0f, 1.0f), int32(180));
    CHECK_EQ(DeathKnight::ScourgeStrikeShadow(1000, 3, 18, 0, 0, 1.0f, 1.0f), int32(540));
}

TEST(DeathKnightScourgeStrike_TheGlyphTheSetAndTheDebuffRaiseItEachOnce)
{
    CHECK_EQ(DeathKnight::ScourgeStrikeShadow(1000, 2, 18, 30, 0, 1.0f, 1.0f), int32(468));
    CHECK_EQ(DeathKnight::ScourgeStrikeShadow(1000, 2, 18, 0, 20, 1.0f, 1.0f), int32(432));
    CHECK_EQ(DeathKnight::ScourgeStrikeShadow(1000, 2, 18, 0, 0, 1.0f, 1.08f), int32(389));
    CHECK_EQ(DeathKnight::ScourgeStrikeShadow(1000, 2, 18, 30, 20, 1.0f, 1.0f), int32(562));
}

TEST(DeathKnightScourgeStrike_NoHitAndNoDiseaseIsNoShadowPart)
{
    CHECK_EQ(DeathKnight::ScourgeStrikeShadow(0, 2, 18, 30, 20, 1.2f, 1.08f), int32(0));
    CHECK_EQ(DeathKnight::ScourgeStrikeShadow(1000, 0, 18, 0, 0, 1.0f, 1.0f), int32(0));
}

TEST(DeathKnightScourgeStrike_TheShadowPartRollsNoAvoidanceAndStartsNoProcs)
{
    CHECK(Spells::RollsNoAvoidance(70890));
    CHECK(!Spells::RollsNoAvoidance(55090));
    CHECK(Spells::CastStartsNoProcs(70890));
    CHECK(!Spells::CastStartsNoProcs(55090));
    CHECK(!Spells::CastStartsNoProcs(70889));
}
