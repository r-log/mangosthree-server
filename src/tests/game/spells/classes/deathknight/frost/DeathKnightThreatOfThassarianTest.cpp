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

/// Tests of deathknight/frost/ThreatOfThassarian.cpp: the launch rows of the six strikes and the effect-value rows of
/// the five off-hand spells with a fixed part (in the game's table and the golden too), and the two leaves.

#include "support/TestHarness.h"
#include "support/SpellHandlerGolden.h"
#include "spells/classes/deathknight/frost/ThreatOfThassarian.h"
#include "spells/hooks/EffectValueHook.h"
#include "spells/hooks/LaunchHook.h"
#include "spells/hooks/Register.h"

#include <cstddef>
#include <utility>

TEST(DeathKnightThreatOfThassarian_TheFileHoldsTwelveRowsInTheGame)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(DeathKnight::RegisterThreatOfThassarian(registry), uint32(12));
    CHECK_EQ(registry.Count(), std::size_t(12));
    CHECK_EQ(registry.CountAt(LaunchHook::Key), std::size_t(6));
    CHECK_EQ(registry.CountAt(EffectValueHook::Key), std::size_t(6));
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    for (uint32 spell : { 45462u, 45902u, 49020u, 49143u, 49998u, 56815u })
    {
        CHECK(registry.Find<LaunchHook>(spell) != NULL);
        CHECK(game.Find<LaunchHook>(spell) == registry.Find<LaunchHook>(spell));
        CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(LaunchHook::Key), spell)));
    }
    for (uint32 spell : { 66188u, 66196u, 66198u, 66215u, 66216u, 66217u })
    {
        CHECK(registry.Find<EffectValueHook>(spell) != NULL);
        CHECK(game.Find<EffectValueHook>(spell) == registry.Find<EffectValueHook>(spell));
        CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(EffectValueHook::Key), spell)));
    }
}

TEST(DeathKnightThreatOfThassarian_EachStrikeHasItsOffHandSpellAndNoOtherSpellHasOne)
{
    CHECK_EQ(DeathKnight::OffHandStrikeOf(45462), uint32(66216));
    CHECK_EQ(DeathKnight::OffHandStrikeOf(45902), uint32(66215));
    CHECK_EQ(DeathKnight::OffHandStrikeOf(49020), uint32(66198));
    CHECK_EQ(DeathKnight::OffHandStrikeOf(49143), uint32(66196));
    CHECK_EQ(DeathKnight::OffHandStrikeOf(49998), uint32(66188));
    CHECK_EQ(DeathKnight::OffHandStrikeOf(56815), uint32(66217));
    // Festering, Necrotic, Heart and Scourge Strike
    for (uint32 spell : { 85948u, 73975u, 55050u, 55090u, 0u })
    {
        CHECK_EQ(DeathKnight::OffHandStrikeOf(spell), uint32(0));
    }
}

TEST(DeathKnightThreatOfThassarian_TheFixedPartIsDoubled)
{
    CHECK_EQ(DeathKnight::OffHandFixedValue(325), int32(650));
}
