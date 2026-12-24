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

/// Tests of deathknight/frost/PathOfFrost.cpp: the rows it registers, in the game's table and the golden too; and the
/// pair of Path of Frost and its safe fall that stands together. The bodies need a map and client spells; the death
/// knight's scenarios judge them.

#include "support/TestHarness.h"
#include "support/SpellHandlerGolden.h"
#include "spells/classes/deathknight/frost/PathOfFrost.h"
#include "spells/data/tables/StackingTables.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/hooks/AuraApplyHook.h"
#include "spells/hooks/AuraRemoveHook.h"

#include <cstddef>
#include <utility>

TEST(DeathKnightPathOfFrost_TheFileHoldsItsRowsInTheGame)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(DeathKnight::RegisterPathOfFrost(registry), uint32(2));
    CHECK_EQ(registry.Count(), std::size_t(2));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(registry.Find<AuraApplyHook>(3714) != NULL);
    CHECK(game.Find<AuraApplyHook>(3714) == registry.Find<AuraApplyHook>(3714));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AuraApplyHook::Key), uint32(3714))));
    CHECK(registry.Find<AuraRemoveHook>(3714) != NULL);
    CHECK(game.Find<AuraRemoveHook>(3714) == registry.Find<AuraRemoveHook>(3714));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AuraRemoveHook::Key), uint32(3714))));
}

TEST(DeathKnightPathOfFrost_PathOfFrostAndItsSafeFallStandTogether)
{
    CHECK(Spells::DeathKnightSpellsStack(3714, 93061));
    CHECK(Spells::DeathKnightSpellsStack(93061, 3714));

    CHECK(!Spells::DeathKnightSpellsStack(3714, 3714));
    CHECK(!Spells::DeathKnightSpellsStack(93061, 93061));
    CHECK(!Spells::DeathKnightSpellsStack(3714, 59307));
    CHECK(!Spells::DeathKnightSpellsStack(59307, 93061));
}
