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

/// Tests of deathknight/blood/DeathStrike.cpp: the two rows it registers (the damage record on Death Strike Enabler and
/// Death Strike's heal after the cast) and the heal's number. The bodies need a unit on a map and are the harness
/// scenarios' to prove.

#include "support/TestHarness.h"
#include "support/SpellHandlerGolden.h"
#include "spells/classes/deathknight/blood/DeathStrike.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/hooks/AfterCastHook.h"
#include "spells/hooks/DamageTakenHook.h"

#include <cstddef>
#include <utility>

TEST(DeathKnightDeathStrike_TheFileHoldsTheRecordAndTheHealInTheGame)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(DeathKnight::RegisterDeathStrike(registry), uint32(2));
    CHECK_EQ(registry.Count(), std::size_t(2));
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(registry.Find<DamageTakenHook>(89832) != NULL);
    CHECK(game.Find<DamageTakenHook>(89832) == registry.Find<DamageTakenHook>(89832));
    CHECK(registry.Find<AfterCastHook>(49998) != NULL);
    CHECK(game.Find<AfterCastHook>(49998) == registry.Find<AfterCastHook>(49998));
    // the off-hand strike heals nothing: one strike, one heal
    CHECK(registry.Find<AfterCastHook>(66188) == NULL);
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(DamageTakenHook::Key), uint32(89832))));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AfterCastHook::Key), uint32(49998))));
}

TEST(DeathKnightDeathStrike_HealsTheShareOfTheDamageOrTheMinimum)
{
    // nothing lost, or little: 7 percent of the maximum
    CHECK_EQ(DeathKnight::DeathStrikeHeal(0, 100000, 20.0f, 7, 0), uint32(7000));
    CHECK_EQ(DeathKnight::DeathStrikeHeal(30000, 100000, 20.0f, 7, 0), uint32(7000));
    // the share once it passes the minimum
    CHECK_EQ(DeathKnight::DeathStrikeHeal(50000, 100000, 20.0f, 7, 0), uint32(10000));
    // Dark Succor's minimum
    CHECK_EQ(DeathKnight::DeathStrikeHeal(50000, 100000, 20.0f, 20, 0), uint32(20000));
}

TEST(DeathKnightDeathStrike_TheTalentRaisesTheWholeHeal)
{
    CHECK_EQ(DeathKnight::DeathStrikeHeal(0, 100000, 20.0f, 7, 45), uint32(10150));
    CHECK_EQ(DeathKnight::DeathStrikeHeal(50000, 100000, 20.0f, 7, 15), uint32(11500));
}

TEST(DeathKnightDeathStrike_DoesNotOverflowOnLargeDamage)
{
    CHECK_EQ(DeathKnight::DeathStrikeHeal(200000000u, 100000, 20.0f, 7, 45), uint32(58000000));
    CHECK_EQ(DeathKnight::DeathStrikeHeal(4000000000u, 4000000000u, 100.0f, 7, 45), uint32(2147483647));
}
