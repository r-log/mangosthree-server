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

/// Tests of spells/classes/shaman/restoration/NaturesBlessing.cpp: the five done rows it registers, in the game's table
/// too with Chain Heal's row of ChainHeal.cpp, the multiplier by rank and shield, and what the rows leave alone.
/// Scenario 1721 records each heal on a shielded and an unshielded friend.

#include "support/TestHarness.h"
#include "spells/classes/shaman/restoration/NaturesBlessing.h"
#include "spells/hooks/DamageDoneHook.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "game/spells/classes/shaman/ShamanTestHelpers.h"

#include <cstddef>

using namespace ShamanTests;

namespace
{
    // Healing Wave, Healing Surge, Riptide, Unleash Life and Greater Healing Wave: the heals the file's rows sit on
    uint32 const BLESSED_HEALS[] = { 331, 8004, 61295, 73685, 77472 };
    uint32 const CHAIN_HEAL = 1064;
}

TEST(ShamanNaturesBlessing_TheFileHoldsItsFiveDoneRowsInTheGame)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Shaman::RegisterNaturesBlessing(registry), uint32(5));
    CHECK_EQ(registry.Count(), std::size_t(5));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(DamageDoneHook::Key), std::size_t(5));
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    for (uint32 spellId : BLESSED_HEALS)
    {
        CHECK(registry.Find<DamageDoneHook>(spellId) != NULL);
        CHECK(game.Find<DamageDoneHook>(spellId) == registry.Find<DamageDoneHook>(spellId));
    }
    // Chain Heal's row is the Chain Heal file's (one file for a spell's rows)
    CHECK(registry.Find<DamageDoneHook>(CHAIN_HEAL) == NULL);
    CHECK(game.Find<DamageDoneHook>(CHAIN_HEAL) != NULL);
}

TEST(ShamanNaturesBlessing_TheMultiplierIsThePercentOnAShieldedTargetAlone)
{
    // Ranks 1 to 3 (6, 12 and 18 percent) on a target holding the shaman's Earth Shield
    CHECK(Shaman::NaturesBlessingMultiplier(6, true) == 1.06f);
    CHECK(Shaman::NaturesBlessingMultiplier(12, true) == 1.12f);
    CHECK(Shaman::NaturesBlessingMultiplier(18, true) == 1.18f);
    // No Earth Shield, no raise
    CHECK(Shaman::NaturesBlessingMultiplier(18, false) == 1.0f);
    // No rank held, no raise
    CHECK(Shaman::NaturesBlessingMultiplier(0, true) == 1.0f);
    CHECK(Shaman::NaturesBlessingMultiplier(-5, true) == 1.0f);
}

TEST(ShamanNaturesBlessing_ACasterWithNoRankLeavesTheDoneMultiplierAlone)
{
    SpellHandlerRegistry registry;
    Shaman::RegisterNaturesBlessing(registry);
    BareCreature caster;
    caster.Be(50249, 4);
    BareCreature victim;
    victim.Be(50249, 5);
    CHECK(Shaman::NaturesBlessingMultiplier(caster, victim) == 1.0f);

    SpellRowStorage storage;
    SpellEntry const& heal = SpellRow(storage, 331);
    float done = 1.25f;
    DamageDoneContext ctx(caster, victim, heal, HEAL, done);
    CHECK(registry.Dispatch<DamageDoneHook>(331, ctx).IsContinue());
    CHECK(done == 1.25f);
}
