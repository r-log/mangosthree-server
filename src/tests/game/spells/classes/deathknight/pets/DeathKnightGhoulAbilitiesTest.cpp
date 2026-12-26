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

/// Tests of deathknight/pets/GhoulAbilities.cpp: the four dummy rows and the spell each dummy casts. The casts need a
/// map: a scenario of the death knight's campaign judges them.

#include "support/TestHarness.h"
#include "support/SpellHandlerGolden.h"
#include "spells/classes/deathknight/pets/GhoulAbilities.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/hooks/DummyEffectHook.h"

#include <cstddef>
#include <utility>

TEST(DeathKnightGhoulAbilities_TheFileHoldsADummyRowForEachAbility)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(DeathKnight::RegisterGhoulAbilities(registry), uint32(4));
    CHECK_EQ(registry.Count(), std::size_t(4));
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    for (uint32 spellId : { 47468u, 47481u, 47482u, 47484u })
    {
        CHECK(registry.Find<DummyEffectHook>(spellId) != NULL);
        CHECK(game.Find<DummyEffectHook>(spellId) == registry.Find<DummyEffectHook>(spellId));
        CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(DummyEffectHook::Key), spellId)));
    }
}

TEST(DeathKnightGhoulAbilities_EachDummyNamesItsSecondSpell)
{
    CHECK_EQ(DeathKnight::GhoulStrikeOf(47468, false), uint32(91776));
    CHECK_EQ(DeathKnight::GhoulStrikeOf(47481, false), uint32(91800));
    CHECK_EQ(DeathKnight::GhoulStrikeOf(47482, false), uint32(91809));
    CHECK_EQ(DeathKnight::GhoulStrikeOf(47484, false), uint32(91838));
    CHECK_EQ(DeathKnight::GhoulStrikeOf(91776, false), uint32(0));
    CHECK_EQ(DeathKnight::GhoulStrikeOf(0, false), uint32(0));
}

TEST(DeathKnightGhoulAbilities_ATransformedGhoulNamesTheStrongerSpell)
{
    CHECK_EQ(DeathKnight::GhoulStrikeOf(47468, true), uint32(91778));
    CHECK_EQ(DeathKnight::GhoulStrikeOf(47481, true), uint32(91797));
    CHECK_EQ(DeathKnight::GhoulStrikeOf(47482, true), uint32(91802));
    CHECK_EQ(DeathKnight::GhoulStrikeOf(47484, true), uint32(91837));
    CHECK_EQ(DeathKnight::GhoulStrikeOf(91778, true), uint32(0));
    CHECK_EQ(DeathKnight::GhoulStrikeOf(0, true), uint32(0));
}
