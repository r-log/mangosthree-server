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

/// Tests of deathknight/unholy/AntiMagicZone.cpp: its two rows (in the game's table and the golden too) and the
/// zone's share of a blow and the health it is left. The zone's end and the fight it does not start need a map: a
/// scenario of the death knight's campaign judges them.

#include "support/TestHarness.h"
#include "support/SpellHandlerGolden.h"
#include "spells/classes/deathknight/unholy/AntiMagicZone.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/hooks/AbsorbHook.h"
#include "spells/hooks/EffectValueHook.h"

#include <cstddef>
#include <utility>

TEST(DeathKnightAntiMagicZone_TheFileHoldsAnEffectValueAndAnAbsorbRowInTheGame)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(DeathKnight::RegisterAntiMagicZone(registry), uint32(2));
    CHECK_EQ(registry.Count(), std::size_t(2));
    CHECK_EQ(registry.CountAt(EffectValueHook::Key), std::size_t(1));
    CHECK_EQ(registry.CountAt(AbsorbHook::Key), std::size_t(1));
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(game.Find<EffectValueHook>(51052) == registry.Find<EffectValueHook>(51052));
    CHECK(game.Find<AbsorbHook>(50461) == registry.Find<AbsorbHook>(50461));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(EffectValueHook::Key), uint32(51052))));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AbsorbHook::Key), uint32(50461))));
}

TEST(DeathKnightAntiMagicZone_TakesItsPercentOfABlow)
{
    CHECK_EQ(DeathKnight::AntiMagicZoneShare(0, 75), int32(0));
    CHECK_EQ(DeathKnight::AntiMagicZoneShare(2000, 0), int32(0));
    CHECK_EQ(DeathKnight::AntiMagicZoneShare(20000, 75), int32(15000));
    CHECK_EQ(DeathKnight::AntiMagicZoneShare(1, 75), int32(0));
    CHECK_EQ(DeathKnight::AntiMagicZoneShare(2000000000, 75), int32(1500000000));
}

TEST(DeathKnightAntiMagicZone_AnEmptiedZoneIsLeftAtOneHealth)
{
    CHECK_EQ(DeathKnight::AntiMagicZoneHealthLeft(5000, 5000), uint32(1));
    CHECK_EQ(DeathKnight::AntiMagicZoneHealthLeft(5000, 4999), uint32(1));
    CHECK_EQ(DeathKnight::AntiMagicZoneHealthLeft(5000, 4998), uint32(2));
    CHECK_EQ(DeathKnight::AntiMagicZoneHealthLeft(1, 0), uint32(1));
    CHECK_EQ(DeathKnight::AntiMagicZoneHealthLeft(1, 750), uint32(1));
}
