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

/// Tests of the set bonuses of tiers 12 and 13 (ItemSpells.cpp of spells/classes/deathknight): the rows it registers
/// (in the game's table and the golden too), the Fire share, the charges of Freezing Fog, the chance of Runic Mastery
/// and the damage table's entry.

#include "support/TestHarness.h"
#include "support/SpellHandlerGolden.h"
#include "spells/classes/deathknight/ItemSpells.h"
#include "spells/data/tables/DamageTables.h"
#include "spells/hooks/AfterHitHook.h"
#include "spells/hooks/AuraApplyHook.h"
#include "spells/hooks/AuraRemoveHook.h"
#include "spells/hooks/OnProcHook.h"
#include "spells/hooks/PeriodicTickHook.h"
#include "spells/hooks/Register.h"

#include <cstddef>
#include <utility>

TEST(DeathKnightSetBonuses_TheRowsAreInTheGameAndTheGolden)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(DeathKnight::RegisterItemSpells(registry), uint32(10));
    CHECK_EQ(registry.CountAt(PeriodicTickHook::Key), std::size_t(1));
    CHECK_EQ(registry.CountAt(AfterHitHook::Key), std::size_t(3));
    CHECK_EQ(registry.CountAt(OnProcHook::Key), std::size_t(3));

    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(game.Find<PeriodicTickHook>(98971) == registry.Find<PeriodicTickHook>(98971));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(PeriodicTickHook::Key), uint32(98971))));
    // 98970's two rows end Smoldering Rune with the set and give it back to a set put on again at once
    CHECK(registry.Find<AuraApplyHook>(98970) != NULL);
    CHECK(game.Find<AuraApplyHook>(98970) == registry.Find<AuraApplyHook>(98970));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AuraApplyHook::Key), uint32(98970))));
    CHECK(registry.Find<AuraRemoveHook>(98970) != NULL);
    CHECK(game.Find<AuraRemoveHook>(98970) == registry.Find<AuraRemoveHook>(98970));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AuraRemoveHook::Key), uint32(98970))));
    for (uint32 spell : { 49020u, 70890u, 66198u })
    {
        CHECK(registry.Find<AfterHitHook>(spell) != NULL);
        CHECK(game.Find<AfterHitHook>(spell) == registry.Find<AfterHitHook>(spell));
        CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AfterHitHook::Key), spell)));
    }
    for (uint32 rank : { 49188u, 56822u, 59057u })
    {
        CHECK(registry.Find<OnProcHook>(rank) != NULL);
        CHECK(game.Find<OnProcHook>(rank) == registry.Find<OnProcHook>(rank));
        CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(OnProcHook::Key), rank)));
    }
}

TEST(DeathKnightSetBonuses_FlamingTormentIsSixPercentOfTheHit)
{
    CHECK_EQ(DeathKnight::FlamingTormentPoints(10000, 6), int32(600));
    CHECK_EQ(DeathKnight::FlamingTormentPoints(1999, 6), int32(119));
    CHECK_EQ(DeathKnight::FlamingTormentPoints(16, 6), int32(0));
    CHECK_EQ(DeathKnight::FlamingTormentPoints(10000, 0), int32(0));
    CHECK(Spells::DamageTakesNoDoneBonus(99000));
}

TEST(DeathKnightSetBonuses_FreezingFogHoldsTwoChargesWhenTheRollLands)
{
    CHECK_EQ(DeathKnight::FreezingFogCharges(true), uint32(2));
    CHECK_EQ(DeathKnight::FreezingFogCharges(false), uint32(1));
}

TEST(DeathKnightSetBonuses_RunicMasteryTakesTheChanceOfWhatRunicEmpowermentDid)
{
    CHECK_EQ(DeathKnight::RunicMasteryChance(true, false, 25, 40), int32(40));
    CHECK_EQ(DeathKnight::RunicMasteryChance(false, true, 25, 40), int32(25));
    CHECK_EQ(DeathKnight::RunicMasteryChance(false, false, 25, 40), int32(0));
}
