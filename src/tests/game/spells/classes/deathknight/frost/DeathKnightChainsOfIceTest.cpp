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

/// Tests of deathknight/frost/ChainsOfIce.cpp: the rows it registers, in the game's table and the golden
/// too, and its leaf.
/// Its bodies need a map and client spells; the death knight's scenarios judge them.

#include "support/TestHarness.h"
#include "support/SpellHandlerGolden.h"
#include "spells/classes/deathknight/frost/ChainsOfIce.h"
#include "spells/data/tables/StackingTables.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/hooks/EffectValueHook.h"
#include "spells/hooks/PreHitHook.h"

#include <cstddef>
#include <utility>

TEST(DeathKnightChainsOfIce_TheFileHoldsItsRowsInTheGame)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(DeathKnight::RegisterChainsOfIce(registry), uint32(2));
    CHECK_EQ(registry.Count(), std::size_t(2));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(registry.Find<PreHitHook>(45524) != NULL);
    CHECK(game.Find<PreHitHook>(45524) == registry.Find<PreHitHook>(45524));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(PreHitHook::Key), uint32(45524))));
    CHECK(registry.Find<EffectValueHook>(45524) != NULL);
    CHECK(game.Find<EffectValueHook>(45524) == registry.Find<EffectValueHook>(45524));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(EffectValueHook::Key), uint32(45524))));
}

TEST(DeathKnightChainsOfIce_TheShareIsEightHundredthsOfAttackPower)
{
    CHECK_EQ(DeathKnight::ChainsOfIceAttackPowerShare(10000.0f), int32(800));
    CHECK_EQ(DeathKnight::ChainsOfIceAttackPowerShare(0.0f), int32(0));
    CHECK_EQ(DeathKnight::ChainsOfIceAttackPowerShare(999.0f), int32(79));
}

TEST(DeathKnightChainsOfIce_TheSlowAndAChilblainsRootStandTogether)
{
    for (uint32 root : { 96293u, 96294u })
    {
        CHECK(Spells::DeathKnightSpellsStack(45524, root));
        CHECK(Spells::DeathKnightSpellsStack(root, 45524));
        CHECK(!Spells::DeathKnightSpellsStack(root, root));
    }
    CHECK(!Spells::DeathKnightSpellsStack(96293, 96294));
    CHECK(!Spells::DeathKnightSpellsStack(96294, 96293));
    CHECK(!Spells::DeathKnightSpellsStack(45524, 45524));
}
