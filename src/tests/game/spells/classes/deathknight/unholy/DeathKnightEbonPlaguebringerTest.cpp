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

/// Tests of deathknight/unholy/EbonPlaguebringer.cpp: the five rows (in the game's table and the golden too) and the
/// events that put the plague. The plague itself needs a held aura on a target; a scenario judges it.

#include "support/TestHarness.h"
#include "support/SpellHandlerGolden.h"
#include "spells/classes/deathknight/unholy/EbonPlaguebringer.h"
#include "spells/data/SpellMgr.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/OnProcHook.h"
#include "spells/hooks/PreHitHook.h"

#include <cstddef>
#include <utility>

TEST(DeathKnightEbonPlaguebringer_TheFileHoldsItsRowsInTheGame)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(DeathKnight::RegisterEbonPlaguebringer(registry), uint32(5));
    CHECK_EQ(registry.Count(), std::size_t(5));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    for (uint32 rank : { 51099u, 51160u })
    {
        CHECK(registry.Find<CheckProcHook>(rank) != NULL);
        CHECK(game.Find<CheckProcHook>(rank) == registry.Find<CheckProcHook>(rank));
        CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(CheckProcHook::Key), rank)));
        CHECK(registry.Find<OnProcHook>(rank) != NULL);
        CHECK(game.Find<OnProcHook>(rank) == registry.Find<OnProcHook>(rank));
        CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(OnProcHook::Key), rank)));
    }
    CHECK(registry.Find<PreHitHook>(65142) != NULL);
    CHECK(game.Find<PreHitHook>(65142) == registry.Find<PreHitHook>(65142));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(PreHitHook::Key), uint32(65142))));
}

TEST(DeathKnightEbonPlaguebringer_OnlyTheFourAbilitiesThatLanded)
{
    // Plague Strike, Icy Touch, Chains of Ice and Outbreak
    for (uint32 spellId : { 45462u, 45477u, 45524u, 77575u })
    {
        CHECK(DeathKnight::PutsEbonPlague(spellId, true, PROC_EX_NORMAL_HIT));
        CHECK(DeathKnight::PutsEbonPlague(spellId, true, PROC_EX_CRITICAL_HIT));
        CHECK(!DeathKnight::PutsEbonPlague(spellId, false, PROC_EX_NORMAL_HIT));
        CHECK(!DeathKnight::PutsEbonPlague(spellId, true, PROC_EX_MISS));
        CHECK(!DeathKnight::PutsEbonPlague(spellId, true, PROC_EX_DODGE));
        CHECK(!DeathKnight::PutsEbonPlague(spellId, true, PROC_EX_IMMUNE));
        CHECK(!DeathKnight::PutsEbonPlague(spellId, true, PROC_EX_CAST_END));
    }
    // Pestilence, Festering Strike and a white swing
    CHECK(!DeathKnight::PutsEbonPlague(50842, true, PROC_EX_NORMAL_HIT));
    CHECK(!DeathKnight::PutsEbonPlague(85948, true, PROC_EX_NORMAL_HIT));
    CHECK(!DeathKnight::PutsEbonPlague(0, true, PROC_EX_NORMAL_HIT));
    // the diseases the abilities put and the off hand's Plague Strike: the plague is put once for one ability
    CHECK(!DeathKnight::PutsEbonPlague(55078, true, PROC_EX_NORMAL_HIT));
    CHECK(!DeathKnight::PutsEbonPlague(55095, true, PROC_EX_NORMAL_HIT));
    CHECK(!DeathKnight::PutsEbonPlague(66216, true, PROC_EX_NORMAL_HIT));
}
