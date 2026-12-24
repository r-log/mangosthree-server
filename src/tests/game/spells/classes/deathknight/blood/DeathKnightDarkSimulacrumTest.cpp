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

/// Tests of deathknight/blood/DarkSimulacrum.cpp: the check-proc and on-proc rows it registers on the ward (in the
/// game's table and the golden too) and which spells the ward copies. The proc casts the copy buff on the knight, which
/// needs a map: the death knight's Dark Simulacrum scenario judges it.

#include "support/TestHarness.h"
#include "support/SpellHandlerGolden.h"
#include "spells/classes/deathknight/blood/DarkSimulacrum.h"
#include "spells/ActionBarOverride.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/OnProcHook.h"
#include "data/dbc/SharedDefines.h"

#include <cstddef>
#include <utility>

TEST(DeathKnightDarkSimulacrum_TheFileHoldsAProcCheckAndAProcInTheGame)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(DeathKnight::RegisterDarkSimulacrum(registry), uint32(2));
    CHECK_EQ(registry.Count(), std::size_t(2));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(registry.Find<CheckProcHook>(77606) != NULL);
    CHECK(registry.Find<OnProcHook>(77606) != NULL);
    CHECK(game.Find<CheckProcHook>(77606) == registry.Find<CheckProcHook>(77606));
    CHECK(game.Find<OnProcHook>(77606) == registry.Find<OnProcHook>(77606));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(CheckProcHook::Key), uint32(77606))));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(OnProcHook::Key), uint32(77606))));
    CHECK_EQ(DeathKnight::DARK_SIMULACRUM_COPY, uint32(77616));
}

TEST(DeathKnightDarkSimulacrum_OnlyASpellThatSpendsManaIsCopied)
{
    // a flat or a percent mana cost counts; no cost and another power do not
    CHECK(DeathKnight::DarkSimulacrumCopies(POWER_MANA, 100, 0, false, false));
    CHECK(DeathKnight::DarkSimulacrumCopies(POWER_MANA, 0, 13, false, false));
    CHECK(!DeathKnight::DarkSimulacrumCopies(POWER_MANA, 0, 0, false, false));
    CHECK(!DeathKnight::DarkSimulacrumCopies(POWER_RAGE, 100, 0, false, false));
    CHECK(!DeathKnight::DarkSimulacrumCopies(POWER_RUNIC_POWER, 200, 0, false, false));
    // a player's helpful spell is copied, a creature's is not
    CHECK(DeathKnight::DarkSimulacrumCopies(POWER_MANA, 0, 13, false, true));
    CHECK(!DeathKnight::DarkSimulacrumCopies(POWER_MANA, 0, 13, true, true));
    CHECK(DeathKnight::DarkSimulacrumCopies(POWER_MANA, 0, 13, true, false));
}

TEST(DeathKnightDarkSimulacrum_OnlyTheCopysCastIsFree)
{
    CHECK(Spells::OverrideCastsFree(DeathKnight::DARK_SIMULACRUM_COPY));
    CHECK(!Spells::OverrideCastsFree(DeathKnight::DARK_SIMULACRUM));
}