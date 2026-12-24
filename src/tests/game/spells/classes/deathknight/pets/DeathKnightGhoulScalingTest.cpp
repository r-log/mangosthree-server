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

/// Tests of deathknight/pets/GhoulScaling.cpp: the two AuraAmount rows, the shares and a guardian's numbers. The
/// casts need a map: a scenario of the death knight's campaign judges them.

#include "support/TestHarness.h"
#include "support/SpellHandlerGolden.h"
#include "combat/PetOwnerShare.h"
#include "spells/classes/deathknight/pets/GhoulScaling.h"
#include "spells/data/tables/SummonPetTables.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/hooks/AuraAmountHook.h"

#include <cstddef>
#include <utility>

TEST(DeathKnightGhoulScaling_TheFileHoldsTheTwoAmountRows)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(DeathKnight::RegisterGhoulScaling(registry), uint32(2));
    CHECK_EQ(registry.Count(), std::size_t(2));
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    for (uint32 spellId : { 54566u, 110474u })
    {
        CHECK(registry.Find<AuraAmountHook>(spellId) != NULL);
        CHECK(game.Find<AuraAmountHook>(spellId) == registry.Find<AuraAmountHook>(spellId));
        CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AuraAmountHook::Key), spellId)));
        CHECK(Spells::PetScalingPassive(spellId));
    }
    CHECK(Spells::PetScalingPassive(51996));
    CHECK(Spells::PetScalingPassive(61697));
}

TEST(DeathKnightGhoulScaling_TheSharesOfTheCapture)
{
    CHECK_EQ(DeathKnight::GhoulShare(7543, 0.4785, 0), int32(3609));
    CHECK_EQ(DeathKnight::GhoulShare(7571, 0.4785, 0), int32(3622));
    CHECK_EQ(DeathKnight::GhoulShare(1000, 1.01, 0), int32(1010));
    CHECK_EQ(DeathKnight::GhoulShare(1000, 1.01, 40), int32(1410));
}

TEST(DeathKnightGhoulScaling_AGuardiansNumbers)
{
    Shared::GuardianNumbers const first =
        DeathKnight::GhoulNumbers(1000, 7543, 0, 14921, 243, 319.0f, 480.0f, 2000, 1.0f);
    CHECK_EQ(first.health, uint32(65447));
    CHECK_EQ(first.attackPower, int32(2 * (243 + 1010) - 20));
    CHECK_EQ(first.swingMs, uint32(2000));
    CHECK_EQ(first.mana, uint32(0));
    CHECK_EQ(first.weaponMin, 319.0f);
    CHECK_EQ(first.weaponMax, 480.0f);

    CHECK_EQ(DeathKnight::GhoulNumbers(1000, 7571, 0, 14921, 243, 1.0f, 2.0f, 2000, 1.0f).health, uint32(65629));
    // the sniffed ghoul: 1259 ms at a cast haste of 0.62945
    CHECK_EQ(DeathKnight::GhoulNumbers(0, 0, 0, 14921, 243, 1.0f, 2.0f, 2000, 0.62945f).swingMs, uint32(1259));
    // the attack power's share of a swing does not go by the haste
    CHECK_EQ(DeathKnight::GhoulNumbers(0, 0, 0, 14921, 243, 1.0f, 2.0f, 2000, 0.62945f).PowerSwingMs(), uint32(2000));

    // a guardian that names no share swing (the shaman's) takes its own swing time, as before
    Shared::GuardianNumbers other;
    other.swingMs = 1500;
    CHECK_EQ(other.PowerSwingMs(), uint32(1500));
}

TEST(DeathKnightGhoulScaling_TheGhoulsTableFunctions)
{
    CHECK(Combat::PetFollowsOwnerByPassives(26125));
    CHECK(!Combat::PetFollowsOwnerByPassives(24207));
    CHECK(!Combat::PetFollowsOwnerByPassives(510));
    CHECK_EQ(Combat::PetHealthPerStamina(26125), 14.0f);
    CHECK_EQ(Combat::PetHealthPerStamina(24207), 10.0f);
    CHECK_EQ(Combat::PetHealthPerStamina(416), 10.0f);
}
