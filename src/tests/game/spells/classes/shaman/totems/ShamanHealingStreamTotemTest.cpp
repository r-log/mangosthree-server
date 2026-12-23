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

/// Tests of spells/classes/shaman/totems/HealingStreamTotem.cpp: the row it registers, in the game's table too, the
/// tick's amount (the base after the shaman's healing bonus, raised by Soothing Rains' 25 or 50 percent) and the effects
/// the row leaves alone. The row runs on a bare creature (update fields allocated; no world, map, template or AI), so
/// the cases that read the totem's own aura and its owner are scenario 1600's, which records a tick at a known spell
/// power with and without Soothing Rains.

#include "support/TestHarness.h"
#include "spells/classes/shaman/totems/HealingStreamTotem.h"
#include "spells/hooks/DummyEffectHook.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "game/spells/classes/shaman/ShamanTestHelpers.h"

#include <cstddef>
#include <cstdint>

using namespace ShamanTests;

TEST(ShamanHealingStreamTotem_TheFileHoldsItsOneRowInTheGameAndTheOldArmsBranchIsGone)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Shaman::RegisterHealingStreamTotem(registry), uint32(1));
    CHECK_EQ(registry.Count(), std::size_t(1));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(DummyEffectHook::Key), std::size_t(1));
    CHECK(registry.Find<DummyEffectHook>(HEALING_STREAM_TICK) != NULL);
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(game.Find<DummyEffectHook>(HEALING_STREAM_TICK) == registry.Find<DummyEffectHook>(HEALING_STREAM_TICK));
    // The totem's aura (5672), the heal it casts (52042) and the summon (5394) hold no row of the file.
    for (uint32 spellId : { 5672u, 52042u, 5394u })
    {
        CHECK(registry.Find<DummyEffectHook>(spellId) == NULL);
    }
}

TEST(ShamanHealingStreamTotem_TheTickIsTheBonusAmountRaisedBySoothingRains)
{
    struct Vector
    {
        int32 withBonus;
        int32 soothing;
        int32 tick;
    };
    Vector const vectors[] =
    {
        // No Soothing Rains: the amount as it is.
        { 28, 0, 28 }, { 337, 0, 337 },
        // Rank 1 (25) and rank 2 (50) of it, rounded down.
        { 100, 25, 125 }, { 100, 50, 150 }, { 337, 25, 421 }, { 337, 50, 505 }, { 99, 25, 123 }, { 1, 25, 1 },
        // No heal from an amount of nothing or less.
        { 0, 50, 0 }, { -5, 50, 0 },
    };
    for (Vector const& v : vectors)
    {
        CHECK_EQ(Shaman::HealingStreamAmount(v.withBonus, v.soothing), v.tick);
    }
    // No overflow at the largest amount.
    CHECK_EQ(Shaman::HealingStreamAmount(INT32_MAX, 50), INT32_MAX);
    CHECK_EQ(Shaman::HealingStreamAmount(INT32_MAX, 0), INT32_MAX);
}

TEST(ShamanHealingStreamTotem_TheRowLeavesTheEffectsAndTheCastsItDoesNotOwn)
{
    SpellRowStorage storage;
    SpellEntry const& tick = SpellRow(storage, HEALING_STREAM_TICK);
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    BareCreature totem;
    totem.Be(HEALING_STREAM_TOTEM_ENTRY, 1);
    BareCreature friendlyUnit;
    friendlyUnit.Be(50249, 2);
    int32 value = 6;
    int32 word = 0;

    // An effect other than effect 0, and an effect with no unit target: nothing is cast, the value stays.
    DummyEffectContext other(totem, &friendlyUnit, NULL, NULL, tick, EFFECT_INDEX_1, value, ObjectGuid(), NULL, word);
    CHECK(game.Dispatch<DummyEffectHook>(HEALING_STREAM_TICK, other).IsContinue());
    DummyEffectContext untargeted(totem, NULL, NULL, NULL, tick, EFFECT_INDEX_0, value, ObjectGuid(), NULL, word);
    CHECK(game.Dispatch<DummyEffectHook>(HEALING_STREAM_TICK, untargeted).IsContinue());
    CHECK_EQ(value, int32(6));
    CHECK_EQ(word, int32(0));
}
