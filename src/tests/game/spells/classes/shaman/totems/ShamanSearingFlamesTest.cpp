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

/// Tests of spells/classes/shaman/totems/SearingFlames.cpp: the two rows it registers (Searing Bolt's after-hit row and
/// the DoT's periodic-tick row), in the game's table too; the chance of the highest rank held; the word a bolt writes
/// and the tick it gives by stacks; and what the rows do for a heal, for a totem with no owner and for effects that are
/// none of theirs. Scenario 1706 records the stacks and the ticks in play.

#include "support/TestHarness.h"
#include "spells/classes/shaman/totems/SearingFlames.h"
#include "spells/hooks/AfterHitHook.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/PeriodicTickHook.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "game/spells/classes/shaman/ShamanTestHelpers.h"

#include <cstddef>

using namespace ShamanTests;

namespace
{
    uint32 const SEARING_BOLT = 3606;
    uint32 const SEARING_FLAMES_DOT = 77661;
}

TEST(ShamanSearingFlames_TheFileHoldsItsTwoRowsInTheGame)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Shaman::RegisterSearingFlames(registry), uint32(2));
    CHECK_EQ(registry.Count(), std::size_t(2));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(AfterHitHook::Key), std::size_t(1));
    CHECK_EQ(registry.CountAt(PeriodicTickHook::Key), std::size_t(1));
    CHECK(registry.Find<AfterHitHook>(SEARING_BOLT) != NULL);
    CHECK(registry.Find<PeriodicTickHook>(SEARING_FLAMES_DOT) != NULL);
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(game.Find<AfterHitHook>(SEARING_BOLT) == registry.Find<AfterHitHook>(SEARING_BOLT));
    CHECK(game.Find<PeriodicTickHook>(SEARING_FLAMES_DOT) == registry.Find<PeriodicTickHook>(SEARING_FLAMES_DOT));
}

TEST(ShamanSearingFlames_TheChanceIsTheHighestRankHeldAndNoneWithNone)
{
    CHECK_EQ(Shaman::SearingFlamesChance(true, false, false, 33, 67, 100), int32(33));
    CHECK_EQ(Shaman::SearingFlamesChance(false, true, false, 33, 67, 100), int32(67));
    CHECK_EQ(Shaman::SearingFlamesChance(false, false, true, 33, 67, 100), int32(100));
    // Two ranks held at once (a rank not yet replaced): the higher counts.
    CHECK_EQ(Shaman::SearingFlamesChance(true, true, false, 33, 67, 100), int32(67));
    CHECK_EQ(Shaman::SearingFlamesChance(true, true, true, 33, 67, 100), int32(100));
    CHECK_EQ(Shaman::SearingFlamesChance(false, false, false, 33, 67, 100), int32(0));
}

TEST(ShamanSearingFlames_TheWordIsAFifthOfTheBoltAndTheTickIsTheWordAStack)
{
    // 1940 damage: a fifth is 388, and the tick is 388 a stack.
    CHECK_EQ(Shaman::SearingFlamesWord(1940), int32(388));
    CHECK_EQ(Shaman::SearingFlamesWord(1943), int32(388));
    CHECK_EQ(Shaman::SearingFlamesWord(4), int32(0));
    CHECK_EQ(Shaman::SearingFlamesTick(388, 1, 99), uint32(388));
    CHECK_EQ(Shaman::SearingFlamesTick(388, 3, 99), uint32(1164));
    CHECK_EQ(Shaman::SearingFlamesTick(388, 5, 99), uint32(1940));
    // No word (a holder the script did not make): the engine's amount stays.
    CHECK_EQ(Shaman::SearingFlamesTick(0, 4, 99), uint32(99));
}

TEST(ShamanSearingFlames_TheBoltRowLeavesAHealAndATotemWithNoOwnerAlone)
{
    SpellRowStorage storage;
    SpellEntry const& bolt = SpellRow(storage, SEARING_BOLT);
    BareCreature totem;
    totem.Be(2523, 1);
    BareCreature target;
    target.Be(50249, 2);
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();

    AfterHitContext damage(totem, target, bolt, 1940, false, 0, 0, false);
    CHECK(game.Dispatch<AfterHitHook>(SEARING_BOLT, damage).IsContinue());
    AfterHitContext heal(totem, target, bolt, 1940, false, 0, 0, true);
    CHECK(game.Dispatch<AfterHitHook>(SEARING_BOLT, heal).IsContinue());
    CHECK(totem.Auras().GetSpellAuraHolderMap().empty());
    CHECK(target.Auras().GetSpellAuraHolderMap().empty());
}

TEST(ShamanSearingFlames_TheTickRowLeavesADummyTickAndAnotherEffectAlone)
{
    SpellRowStorage storage;
    SpellEntry const& dot = SpellRow(storage, SEARING_FLAMES_DOT);
    BareCreature shaman;
    shaman.Be(50249, 1);
    BareCreature target;
    target.Be(50249, 2);
    HolderStorage holderStorage;
    SpellAuraHolder& holder = EmptyHolder(holderStorage);
    uint32 amount = 123;
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();

    PeriodicTickContext second(target, &shaman, dot, EFFECT_INDEX_1, AuraHandle(holder), amount, false);
    CHECK(game.Dispatch<PeriodicTickHook>(SEARING_FLAMES_DOT, second).IsContinue());
    CHECK_EQ(amount, uint32(123));
    PeriodicTickContext dummy(target, &shaman, dot, EFFECT_INDEX_0, AuraHandle(holder), amount, true);
    CHECK(game.Dispatch<PeriodicTickHook>(SEARING_FLAMES_DOT, dummy).IsContinue());
    CHECK_EQ(amount, uint32(123));
}
