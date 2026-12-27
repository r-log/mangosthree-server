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
#include "data/dbc/SharedDefines.h"
#include "spells/classes/rogue/Rogue.h"
#include "spells/classes/rogue/subtlety/HemorrhageBleed.h"
#include "spells/data/tables/ProcTables.h"
#include "spells/hooks/AfterHitHook.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/handlers/SpellHandlerRegistry.h"

/**
 * @file RogueHemorrhageBleedTest.cpp
 * @brief Glyph of Hemorrhage: the tick of its bleed, the script's key and the procs the bleed's cast starts.
 */

TEST(RogueHemorrhageBleed_ATickIsTheShareOfTheHitOverTheTicksToTheNearest)
{
    CHECK_EQ(Rogue::HemorrhageBleedTick(1000, 40, 8), int32(50));
    CHECK_EQ(Rogue::HemorrhageBleedTick(1010, 40, 8), int32(51));     // 50.5 rounds up
    CHECK_EQ(Rogue::HemorrhageBleedTick(1009, 40, 8), int32(50));     // 50.45 rounds down
    CHECK_EQ(Rogue::HemorrhageBleedTick(10, 40, 8), int32(1));        // 0.5
    CHECK_EQ(Rogue::HemorrhageBleedTick(9, 40, 8), int32(0));
    CHECK_EQ(Rogue::HemorrhageBleedTick(0, 40, 8), int32(0));         // a hit that was absorbed whole
    CHECK_EQ(Rogue::HemorrhageBleedTick(1000, 0, 8), int32(0));
    CHECK_EQ(Rogue::HemorrhageBleedTick(1000, 40, 0), int32(0));
    CHECK_EQ(Rogue::HemorrhageBleedTick(2000000000u, 40, 8), int32(100000000));
}

TEST(RogueHemorrhageBleed_HemorrhageHasTheAfterHitRow)
{
    CHECK(SpellHandlerRegistry::Game().Find<AfterHitHook>(16511) != NULL);
}

TEST(RogueHemorrhageBleed_TheGlyphHasTheRowThatKeepsItsOwnTriggerFromCastingTheBleed)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Rogue::RegisterHemorrhageBleed(registry), uint32(2));
    CHECK(registry.Find<CheckProcHook>(56807) != NULL);
}

TEST(RogueHemorrhageBleed_TheBleedsCastStartsNoProcs)
{
    // else one Hemorrhage would roll the caster's procs twice
    CHECK(Spells::CastStartsNoProcs(89775));
    CHECK(!Spells::CastStartsNoProcs(16511));
}
