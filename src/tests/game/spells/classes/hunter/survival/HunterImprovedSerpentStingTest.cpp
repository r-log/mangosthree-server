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

/// Tests of survival/ImprovedSerpentSting.cpp: the hit of a sting and its three pre-hit rows.

#include "support/TestHarness.h"
#include "support/SpellHandlerGolden.h"
#include "spells/classes/hunter/survival/ImprovedSerpentSting.h"
#include "spells/data/tables/DamageTables.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/hooks/PreHitHook.h"

#include <cstddef>
#include <cstdint>
#include <utility>

TEST(HunterImprovedSerpentSting_TheHitIsAPercentOfAFullSting)
{
    CHECK_EQ(Hunter::ImprovedStingHit(1260, 5, 15), 945);
    CHECK_EQ(Hunter::ImprovedStingHit(1260, 5, 30), 1890);
    CHECK_EQ(Hunter::ImprovedStingHit(461, 5, 15), 345);
    CHECK_EQ(Hunter::ImprovedStingHit(0, 5, 15), 0);
    CHECK_EQ(Hunter::ImprovedStingHit(1260, 0, 15), 0);
    CHECK_EQ(Hunter::ImprovedStingHit(1260, 5, 0), 0);
    CHECK_EQ(Hunter::ImprovedStingHit(-1260, 5, 15), 0);
    CHECK_EQ(Hunter::ImprovedStingHit(INT32_MAX, INT32_MAX, INT32_MAX), INT32_MAX);
}

TEST(HunterImprovedSerpentSting_TheHitTakesNoDoneBonus)
{
    CHECK(Spells::DamageTakesNoDoneBonus(83077));
}

TEST(HunterImprovedSerpentSting_TheFileHoldsItsRowsInTheGame)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Hunter::RegisterImprovedSerpentSting(registry), uint32(3));
    CHECK_EQ(registry.Count(), std::size_t(3));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(PreHitHook::Key), std::size_t(3));
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    for (uint32 spellId : { 1978u, 88453u, 88466u })
    {
        CHECK(registry.Find<PreHitHook>(spellId) != NULL);
        CHECK(game.Find<PreHitHook>(spellId) == registry.Find<PreHitHook>(spellId));
        CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(PreHitHook::Key), spellId)));
    }
}
