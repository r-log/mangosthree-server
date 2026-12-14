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

/// Tests of warrior/arms/ImprovedHamstring.cpp: its three rows (the pre-hit row of Hamstring and one on-proc row for each
/// rank of the talent, in the game's table and the golden too), the note the pre-hit row keeps and the proc cooldown
/// each rank sets (60 and 30 seconds: the first effect's points). Scenario 1878 records the root against the stepped clock.

#include "TestHarness.h"
#include "SpellHandlerGolden.h"
#include "spells/warrior/WarriorTestHelpers.h"
#include "spells/classes/warrior/arms/ImprovedHamstring.h"
#include "spells/handlers/SpellHandlerRegistry.h"

#include <cstddef>
#include <utility>

TEST(WarriorImprovedHamstring_TheFileHoldsAPreHitRowForHamstringAndAnOnProcRowForEachRankInTheGame)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Warrior::RegisterImprovedHamstring(registry), uint32(3));
    CHECK_EQ(registry.Count(), std::size_t(3));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(PreHitHook::Key), std::size_t(1));
    CHECK_EQ(registry.CountAt(OnProcHook::Key), std::size_t(2));
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();

    CHECK(registry.Find<PreHitHook>(Warrior::HAMSTRING) != NULL);
    CHECK(game.Find<PreHitHook>(Warrior::HAMSTRING) == registry.Find<PreHitHook>(Warrior::HAMSTRING));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(PreHitHook::Key), Warrior::HAMSTRING)));

    for (uint32 rank : { Warrior::IMPROVED_HAMSTRING_RANK_1, Warrior::IMPROVED_HAMSTRING_RANK_2 })
    {
        CHECK(registry.Find<OnProcHook>(rank) != NULL);
        CHECK(game.Find<OnProcHook>(rank) == registry.Find<OnProcHook>(rank));
        CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(OnProcHook::Key), rank)));
    }

    // The root holds no row of this file, nor does Hamstring at the on-proc hook.
    CHECK(registry.Find<OnProcHook>(Warrior::IMPROVED_HAMSTRING_ROOT) == NULL);
    CHECK(registry.Find<PreHitHook>(Warrior::IMPROVED_HAMSTRING_ROOT) == NULL);
    CHECK(registry.Find<OnProcHook>(Warrior::HAMSTRING) == NULL);
}

TEST(WarriorImprovedHamstring_TheSpellsAreTheClientsIds)
{
    CHECK_EQ(Warrior::HAMSTRING, uint32(1715));
    CHECK_EQ(Warrior::IMPROVED_HAMSTRING_RANK_1, uint32(12289));
    CHECK_EQ(Warrior::IMPROVED_HAMSTRING_RANK_2, uint32(12668));
    CHECK_EQ(Warrior::IMPROVED_HAMSTRING_ROOT, uint32(23694));
}

TEST(WarriorImprovedHamstring_TheNoteIsOneForAHamstringTheTargetHeldAndZeroForAFirstOne)
{
    CHECK_EQ(Warrior::HamstringReappliedWord(true), int32(1));
    CHECK_EQ(Warrior::HamstringReappliedWord(false), int32(0));
}

TEST(WarriorImprovedHamstring_TheProcCooldownIsTheRanksSecondsInMilliseconds)
{
    CHECK_EQ(Warrior::ImprovedHamstringCooldownMs(60), uint32(60000));
    CHECK_EQ(Warrior::ImprovedHamstringCooldownMs(30), uint32(30000));
    CHECK_EQ(Warrior::ImprovedHamstringCooldownMs(0), uint32(0));
    CHECK_EQ(Warrior::ImprovedHamstringCooldownMs(-5), uint32(0));
}
