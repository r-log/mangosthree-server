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

/// Tests of warrior/arms/SweepingStrikes.cpp and ArmsShared.h: the one on-proc row (in the game's table and the golden
/// too), the two copy spells that start no copy, and the rule of FirstProcOfCast on its two words (a white swing always
/// first, a spell not first again in the update it was first in, first again in the next update). Scenarios 1876 and
/// 1877 record the copy.

#include "support/TestHarness.h"
#include "support/SpellHandlerGolden.h"
#include "game/spells/classes/warrior/WarriorTestHelpers.h"
#include "spells/classes/warrior/arms/SweepingStrikes.h"
#include "spells/classes/warrior/arms/ArmsShared.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/hooks/OnProcHook.h"

#include <cstddef>
#include <utility>

TEST(WarriorSweepingStrikes_TheFileHoldsOneOnProcRow)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Warrior::RegisterSweepingStrikes(registry), uint32(1));
    CHECK_EQ(registry.Count(), std::size_t(1));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(OnProcHook::Key), std::size_t(1));
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(registry.Find<OnProcHook>(12328) != NULL);
    CHECK(game.Find<OnProcHook>(12328) == registry.Find<OnProcHook>(12328));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(OnProcHook::Key), uint32(12328))));

    // The copies hold no row of this file.
    CHECK(registry.Find<OnProcHook>(12723) == NULL);
    CHECK(registry.Find<OnProcHook>(26654) == NULL);
}

TEST(WarriorSweepingStrikes_TheTwoCopiesStartNoCopy)
{
    CHECK_EQ(Warrior::SWEEPING_STRIKES_COPY, uint32(12723));
    CHECK_EQ(Warrior::SWEEPING_STRIKES_OLD_COPY, uint32(26654));
    CHECK(Warrior::IsSweepingStrikesCopy(12723));
    CHECK(Warrior::IsSweepingStrikesCopy(26654));
    for (uint32 other : { 0u, 12328u, 12294u, 845u, 1680u, 46924u })
    {
        CHECK(!Warrior::IsSweepingStrikesCopy(other));
    }
}

TEST(WarriorSweepingStrikes_AWhiteSwingIsAlwaysTheFirstOfItsCast)
{
    int32 spell = 0;
    int32 update = 0;
    CHECK(Warrior::FirstOfCast(spell, update, 0, 1000));
    CHECK(Warrior::FirstOfCast(spell, update, 0, 1000));
    // a swing keeps nothing: the words are as they were
    CHECK_EQ(spell, int32(0));
    CHECK_EQ(update, int32(0));

    // a swing between two targets of one cast leaves the cast's mark standing
    CHECK(Warrior::FirstOfCast(spell, update, 845, 2000));
    CHECK(Warrior::FirstOfCast(spell, update, 0, 2000));
    CHECK(!Warrior::FirstOfCast(spell, update, 845, 2000));
}

TEST(WarriorSweepingStrikes_ASpellIsFirstOnceInAnUpdate)
{
    int32 spell = 0;
    int32 update = 0;
    // Cleave, two targets in one update: the first copies, the second does not
    CHECK(Warrior::FirstOfCast(spell, update, 845, 5000));
    CHECK_EQ(spell, int32(845));
    CHECK_EQ(update, int32(5000));
    CHECK(!Warrior::FirstOfCast(spell, update, 845, 5000));
    CHECK(!Warrior::FirstOfCast(spell, update, 845, 5000));

    // the next update: the same spell is first again
    CHECK(Warrior::FirstOfCast(spell, update, 845, 5100));
    CHECK(!Warrior::FirstOfCast(spell, update, 845, 5100));

    // another spell in the same update is its own cast
    CHECK(Warrior::FirstOfCast(spell, update, 1680, 5100));
    CHECK_EQ(spell, int32(1680));
    CHECK(!Warrior::FirstOfCast(spell, update, 1680, 5100));
}

TEST(WarriorSweepingStrikes_WhirlwindsOffHandHitIsTheSameCastAsItsMainHand)
{
    CHECK_EQ(Warrior::CastKeyOf(44949), uint32(1680));
    for (uint32 other : { 0u, 1680u, 845u, 20240u, 46924u, 12345u })
    {
        CHECK_EQ(Warrior::CastKeyOf(other), other);
    }

    // a dual-wield Whirlwind: the main hand's 1680 and the off-hand's 44949 in one update copy once
    int32 spell = 0;
    int32 update = 0;
    CHECK(Warrior::FirstOfCast(spell, update, Warrior::CastKeyOf(1680), 7000));
    CHECK(!Warrior::FirstOfCast(spell, update, Warrior::CastKeyOf(44949), 7000));
    CHECK(!Warrior::FirstOfCast(spell, update, Warrior::CastKeyOf(1680), 7000));

    // two Retaliation hits (20240) of two attackers in one update share a key and copy once
    CHECK(Warrior::FirstOfCast(spell, update, Warrior::CastKeyOf(20240), 7100));
    CHECK(!Warrior::FirstOfCast(spell, update, Warrior::CastKeyOf(20240), 7100));
}

TEST(WarriorSweepingStrikes_AnOpportunityStrikeIsItsOwnCastAndKeepsNoKey)
{
    // Opportunity Strike (76858) copies as the first of its cast; nothing else does by this rule
    CHECK(Warrior::SweepingStrikesOwnStrike(76858));
    for (uint32 spellId : { 0u, 50622u, 95738u, 1680u, 44949u, 12294u, 12723u, 26654u })
    {
        CHECK(!Warrior::SweepingStrikesOwnStrike(spellId));
    }

    // a tick keyed under the whirlwind stays one cast when an Opportunity Strike lands between its two targets: the
    // strike leaves the words alone, so the second target is a later target
    int32 lastSpell = 0;
    int32 lastUpdate = 0;
    CHECK(Warrior::FirstOfCast(lastSpell, lastUpdate, 50622, 1000));
    CHECK(!Warrior::FirstOfCast(lastSpell, lastUpdate, 50622, 1000));
}
