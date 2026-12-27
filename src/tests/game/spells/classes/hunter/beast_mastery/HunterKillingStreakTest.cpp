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

/// Tests of hunter/beast_mastery/KillingStreak.cpp and Intimidation.cpp: the count of critical Kill Commands and the
/// rows. The casts need a map: the scenarios hunter-killing-streak and hunter-intimidation judge them.

#include "support/TestHarness.h"
#include "support/SpellHandlerGolden.h"
#include "spells/classes/hunter/beast_mastery/Intimidation.h"
#include "spells/classes/hunter/beast_mastery/KillingStreak.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/hooks/AfterCastHook.h"
#include "spells/hooks/AfterHitHook.h"
#include "spells/hooks/CheckProcHook.h"

#include <cstddef>
#include <utility>

TEST(HunterKillingStreak_TwoCriticalsInARowLight)
{
    CHECK_EQ(Hunter::NextStreak(0, true).crits, uint32(1));
    CHECK(!Hunter::NextStreak(0, true).lit);
    CHECK_EQ(Hunter::NextStreak(1, true).crits, uint32(0));
    CHECK(Hunter::NextStreak(1, true).lit);
}

TEST(HunterKillingStreak_AnyOtherBlowStartsAnew)
{
    CHECK_EQ(Hunter::NextStreak(1, false).crits, uint32(0));
    CHECK(!Hunter::NextStreak(1, false).lit);
    CHECK_EQ(Hunter::NextStreak(0, false).crits, uint32(0));
    CHECK(!Hunter::NextStreak(0, false).lit);
}

TEST(HunterKillingStreak_TheFileHoldsThePetsBlowAndTheBuffs)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Hunter::RegisterKillingStreak(registry), uint32(4));
    CHECK_EQ(registry.Count(), std::size_t(4));
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(game.Find<AfterHitHook>(83381) == registry.Find<AfterHitHook>(83381));
    CHECK(game.Find<AfterCastHook>(83381) == registry.Find<AfterCastHook>(83381));
    CHECK(game.Find<CheckProcHook>(94006) == registry.Find<CheckProcHook>(94006));
    CHECK(game.Find<CheckProcHook>(94007) == registry.Find<CheckProcHook>(94007));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AfterHitHook::Key), 83381u)));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AfterCastHook::Key), 83381u)));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(CheckProcHook::Key), 94006u)));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(CheckProcHook::Key), 94007u)));
}

TEST(HunterIntimidation_TheFileHoldsTheCast)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Hunter::RegisterIntimidation(registry), uint32(1));
    CHECK_EQ(registry.Count(), std::size_t(1));
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(game.Find<AfterCastHook>(19577) == registry.Find<AfterCastHook>(19577));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AfterCastHook::Key), 19577u)));
}
