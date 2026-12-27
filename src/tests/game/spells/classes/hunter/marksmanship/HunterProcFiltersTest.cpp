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
#include "spells/classes/hunter/marksmanship/Bombardment.h"
#include "spells/classes/hunter/marksmanship/GlyphOfAimedShot.h"
#include "spells/classes/hunter/marksmanship/GlyphOfSilencingShot.h"
#include "spells/classes/hunter/marksmanship/GoForTheThroat.h"
#include "spells/classes/hunter/marksmanship/Posthaste.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/hooks/AfterCastHook.h"
#include "spells/hooks/CheckProcHook.h"
#include "support/SpellHandlerGolden.h"

#include <utility>

/**
 * @file HunterProcFiltersTest.cpp
 * @brief The rows of Bombardment, Go for the Throat, the glyphs of Aimed Shot and Silencing Shot, and Posthaste.
 */

namespace
{
    bool ChecksProcOf(uint32 spell)
    {
        return SpellHandlerRegistry::Game().Find<CheckProcHook>(spell) != NULL &&
               SpellHandlerGolden::Holds(std::make_pair(uint32(CheckProcHook::Key), spell));
    }
}

TEST(HunterBombardment_BothRanksHaveARow)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Hunter::RegisterBombardment(registry), uint32(2));
    CHECK_EQ(registry.Count(), std::size_t(2));
    CHECK(ChecksProcOf(35104));
    CHECK(ChecksProcOf(35110));
}

TEST(HunterGoForTheThroat_BothRanksHaveARow)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Hunter::RegisterGoForTheThroat(registry), uint32(2));
    CHECK_EQ(registry.Count(), std::size_t(2));
    CHECK(ChecksProcOf(34950));
    CHECK(ChecksProcOf(34954));
}

TEST(HunterGlyphOfAimedShot_TheGlyphHasItsRow)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Hunter::RegisterGlyphOfAimedShot(registry), uint32(1));
    CHECK_EQ(registry.Count(), std::size_t(1));
    CHECK(ChecksProcOf(56824));
}

TEST(HunterGlyphOfSilencingShot_TheGlyphHasItsRow)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Hunter::RegisterGlyphOfSilencingShot(registry), uint32(1));
    CHECK_EQ(registry.Count(), std::size_t(1));
    CHECK(ChecksProcOf(56836));
}

TEST(HunterPosthaste_DisengageHasItsRow)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Hunter::RegisterPosthaste(registry), uint32(1));
    CHECK_EQ(registry.Count(), std::size_t(1));
    CHECK(SpellHandlerRegistry::Game().Find<AfterCastHook>(781) != NULL);
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AfterCastHook::Key), uint32(781))));
}
