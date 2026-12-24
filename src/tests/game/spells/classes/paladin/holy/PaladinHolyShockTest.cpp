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

/// Tests of spells/classes/paladin/holy/HolyShock.cpp: the three rows it registers, in the game's table and the golden
/// too; the spell Holy Shock sends on at a friend and at any other unit; the Holy Power of the strike, kept for a hit
/// and taken away for a miss, through the leaf and through the effect-value row on a bare caster; and the dummy row,
/// which casts nothing for a cast with no unit target. The cast itself (the heal at a friend, the damage at an enemy,
/// the Holy Power, the miss) is scenario 2107's: a cast needs a map.

#include "support/TestHarness.h"
#include "support/SpellHandlerGolden.h"
#include "spells/classes/paladin/holy/HolyShock.h"
#include "game/spells/classes/paladin/PaladinTestHelpers.h"
#include "spells/hooks/AfterCastHook.h"
#include "spells/hooks/DummyEffectHook.h"
#include "spells/hooks/EffectValueHook.h"

#include <cstddef>
#include <utility>

using namespace PaladinTests;

namespace
{
    uint32 const kHolyShock = 20473;
    uint32 const kStrike = 25912;
    uint32 const kHeal = 25914;
}

TEST(PaladinHolyShock_TheFileHoldsItsThreeRowsInTheGameAndTheGolden)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Paladin::RegisterHolyShock(registry), uint32(3));
    CHECK_EQ(registry.Count(), std::size_t(3));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(DummyEffectHook::Key), std::size_t(1));
    CHECK_EQ(registry.CountAt(EffectValueHook::Key), std::size_t(1));
    CHECK_EQ(registry.CountAt(AfterCastHook::Key), std::size_t(1));

    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(registry.Find<DummyEffectHook>(kHolyShock) != NULL);
    CHECK(registry.Find<EffectValueHook>(kStrike) != NULL);
    CHECK(registry.Find<AfterCastHook>(kHolyShock) != NULL);
    CHECK(game.Find<DummyEffectHook>(kHolyShock) == registry.Find<DummyEffectHook>(kHolyShock));
    CHECK(game.Find<EffectValueHook>(kStrike) == registry.Find<EffectValueHook>(kStrike));
    CHECK(game.Find<AfterCastHook>(kHolyShock) == registry.Find<AfterCastHook>(kHolyShock));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(DummyEffectHook::Key), kHolyShock)));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(EffectValueHook::Key), kStrike)));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AfterCastHook::Key), kHolyShock)));

    // The heal and the strike hold no row of their own beyond the strike's effect value.
    CHECK(game.Find<EffectValueHook>(kHeal) == NULL);
    CHECK(game.Find<DummyEffectHook>(kStrike) == NULL);
    CHECK(game.Find<AfterCastHook>(kStrike) == NULL);
}

TEST(PaladinHolyShock_ItSendsTheHealAtAFriendAndTheStrikeAtAnyOtherUnit)
{
    CHECK_EQ(Paladin::HOLY_SHOCK_HEAL, kHeal);
    CHECK_EQ(Paladin::HOLY_SHOCK_STRIKE, kStrike);
    CHECK_EQ(Paladin::HolyShockSpellAt(true), kHeal);
    CHECK_EQ(Paladin::HolyShockSpellAt(false), kStrike);
}

TEST(PaladinHolyShock_ThePointOfHolyPowerStaysForAHitAndGoesForAMiss)
{
    CHECK_EQ(Paladin::HolyShockPowerValue(1, 1), 1);
    CHECK_EQ(Paladin::HolyShockPowerValue(2, 1), 2);
    // A miss takes the point away with a value Spell::EffectEnergize drops (below 0).
    CHECK_EQ(Paladin::HolyShockPowerValue(1, 0), -1);

    SpellHandlerRegistry registry;
    Paladin::RegisterHolyShock(registry);
    BareCreature paladin;
    paladin.Be(50249, 2);
    SpellRowStorage storage;
    SpellEntry const& strike = SpellRow(storage, kStrike);

    // The first effect (the damage) marks the cast's word, and leaves its own value alone.
    int32 word = 0;
    int32 value = 313;
    {
        EffectValueContext ctx(paladin, NULL, strike, EFFECT_INDEX_0, value, NULL, &word);
        CHECK(registry.Dispatch<EffectValueHook>(kStrike, ctx).IsContinue());
    }
    CHECK_EQ(value, 313);
    CHECK_EQ(word, 1);

    // The second effect (the Holy Power) keeps its point when the word was marked.
    value = 1;
    {
        EffectValueContext ctx(paladin, NULL, strike, EFFECT_INDEX_1, value, NULL, &word);
        CHECK(registry.Dispatch<EffectValueHook>(kStrike, ctx).IsContinue());
    }
    CHECK_EQ(value, 1);
    CHECK_EQ(word, 1);

    // ...and loses it when the first effect was never reached.
    word = 0;
    {
        EffectValueContext ctx(paladin, NULL, strike, EFFECT_INDEX_1, value, NULL, &word);
        CHECK(registry.Dispatch<EffectValueHook>(kStrike, ctx).IsContinue());
    }
    CHECK_EQ(value, -1);
    CHECK_EQ(word, 0);

    // A third effect is left as it is.
    value = 77;
    {
        EffectValueContext ctx(paladin, NULL, strike, EFFECT_INDEX_2, value, NULL, &word);
        CHECK(registry.Dispatch<EffectValueHook>(kStrike, ctx).IsContinue());
    }
    CHECK_EQ(value, 77);
}

TEST(PaladinHolyShock_ACastWithNoUnitTargetCastsNothing)
{
    SpellHandlerRegistry registry;
    Paladin::RegisterHolyShock(registry);
    BareCreature paladin;
    paladin.Be(50249, 2);
    SpellRowStorage storage;
    SpellEntry const& shock = SpellRow(storage, kHolyShock);

    int32 value = 0;
    int32 word = 0;
    DummyEffectContext ctx(paladin, NULL, NULL, NULL, shock, EFFECT_INDEX_0, value, ObjectGuid(), NULL, word);
    CHECK(registry.Dispatch<DummyEffectHook>(kHolyShock, ctx).IsReturn());
    CHECK(paladin.Auras().GetSpellAuraHolderMap().empty());
}
