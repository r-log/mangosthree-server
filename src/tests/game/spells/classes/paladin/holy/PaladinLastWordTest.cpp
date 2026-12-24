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

/// Tests of spells/classes/paladin/holy/LastWord.cpp: the one crit-chance row on Word of Glory (85673), in the game's
/// table too, the bonus the leaf reckons (exactly 35 percent counts, a tick of the heal over time gains nothing) and what
/// the row leaves alone: a caster who holds no rank. The
/// chance at 40 and at 30 percent health, for both ranks, is scenario 2143's.

#include "support/TestHarness.h"
#include "spells/classes/paladin/holy/LastWord.h"
#include "spells/data/SpellMgr.h"
#include "game/spells/classes/paladin/PaladinTestHelpers.h"
#include "spells/hooks/CritChanceHook.h"

#include <cstddef>

using namespace PaladinTests;

TEST(PaladinLastWord_TheFileHoldsItsOneRowInTheGame)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Paladin::RegisterLastWord(registry), uint32(1));
    CHECK_EQ(registry.Count(), std::size_t(1));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(CritChanceHook::Key), std::size_t(1));
    CHECK(registry.Find<CritChanceHook>(WORD_OF_GLORY) != NULL);
    CHECK(SpellHandlerRegistry::Game().Find<CritChanceHook>(WORD_OF_GLORY) == registry.Find<CritChanceHook>(WORD_OF_GLORY));
    // the talent's own ranks carry no row
    CHECK(registry.Find<CritChanceHook>(20234) == NULL);
    CHECK(registry.Find<CritChanceHook>(20235) == NULL);
}

TEST(PaladinLastWord_TheBonusIsTheRanksAmountAtThirtyFivePercentHealthOrLessAndNothingElse)
{
    // 35 percent of 100000 is 35000: that counts ("35% or less"), one point above does not
    CHECK_EQ(Paladin::LastWordBonus(35000, 100000, 30, false), 30);
    CHECK_EQ(Paladin::LastWordBonus(35000, 100000, 60, false), 60);
    CHECK_EQ(Paladin::LastWordBonus(35001, 100000, 60, false), 0);
    CHECK_EQ(Paladin::LastWordBonus(30000, 100000, 60, false), 60);
    CHECK_EQ(Paladin::LastWordBonus(40000, 100000, 60, false), 0);
    CHECK_EQ(Paladin::LastWordBonus(1, 100000, 30, false), 30);
    CHECK_EQ(Paladin::LastWordBonus(100000, 100000, 30, false), 0);

    // no amount, a negative one and a unit with no maximum add nothing
    CHECK_EQ(Paladin::LastWordBonus(100, 100000, 0, false), 0);
    CHECK_EQ(Paladin::LastWordBonus(100, 100000, -5, false), 0);
    CHECK_EQ(Paladin::LastWordBonus(0, 0, 60, false), 0);

    // the products stay whole at the largest values
    CHECK_EQ(Paladin::LastWordBonus(1500000000u, 4000000000u, 60, false), 60);
    CHECK_EQ(Paladin::LastWordBonus(1500000001u, 4000000000u, 60, false), 0);
}

TEST(PaladinLastWord_ATickOfTheHealOverTimeGainsNothingAtAnyHealth)
{
    CHECK_EQ(Paladin::LastWordBonus(1000, 100000, 60, true), 0);
    CHECK_EQ(Paladin::LastWordBonus(35000, 100000, 30, true), 0);
}

TEST(PaladinLastWord_ACasterWithNoRankKeepsTheChanceForAHealATickAndADamageTick)
{
    SpellHandlerRegistry registry;
    Paladin::RegisterLastWord(registry);
    BareCreature paladin;
    paladin.Be(50249, 2);
    BareCreature friendUnit;
    friendUnit.Be(50249, 3);
    friendUnit.SetMaxHealth(100000);
    friendUnit.SetHealth(30000);
    SpellRowStorage spellStorage;
    SpellEntry const& wordOfGlory = SpellRow(spellStorage, WORD_OF_GLORY);

    float chance = 12.5f;
    CritChanceContext heal(paladin, friendUnit, wordOfGlory, HEAL, chance);
    CHECK(!heal.periodic);
    SpellHandlerOutcome<void> outcome = registry.Dispatch<CritChanceHook>(WORD_OF_GLORY, heal);
    CHECK(outcome.IsContinue());
    CHECK_EQ(chance, 12.5f);

    chance = 12.5f;
    CritChanceContext healTick(paladin, friendUnit, wordOfGlory, HEAL, chance, true);
    CHECK(healTick.periodic);
    outcome = registry.Dispatch<CritChanceHook>(WORD_OF_GLORY, healTick);
    CHECK(outcome.IsContinue());
    CHECK_EQ(chance, 12.5f);

    chance = 12.5f;
    CritChanceContext tick(paladin, friendUnit, wordOfGlory, DOT, chance);
    outcome = registry.Dispatch<CritChanceHook>(WORD_OF_GLORY, tick);
    CHECK(outcome.IsContinue());
    CHECK_EQ(chance, 12.5f);
}
