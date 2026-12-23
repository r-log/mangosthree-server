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

/// Tests of spells/classes/shaman/totems/TremorTotem.cpp: the row it registers, in the game's table too, the number of
/// holders each of the pulse's three dispels takes, and the row run on a bare creature (update fields allocated; no
/// world, map, template or AI). Scenario 1617 records a friend under two fears and a sleep losing all of them at the
/// first pulse.

#include "support/TestHarness.h"
#include "spells/classes/shaman/totems/TremorTotem.h"
#include "spells/hooks/EffectValueHook.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "game/spells/classes/shaman/ShamanTestHelpers.h"

#include <cstddef>
#include <cstdint>

using namespace ShamanTests;

TEST(ShamanTremorTotem_TheFileHoldsItsOneRowInTheGame)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Shaman::RegisterTremorTotem(registry), uint32(1));
    CHECK_EQ(registry.Count(), std::size_t(1));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(EffectValueHook::Key), std::size_t(1));
    CHECK(registry.Find<EffectValueHook>(TREMOR_TOTEM_EFFECT) != NULL);
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(game.Find<EffectValueHook>(TREMOR_TOTEM_EFFECT) == registry.Find<EffectValueHook>(TREMOR_TOTEM_EFFECT));
    // The summon (8143) and the totem's passive (8145) hold no row of the file.
    for (uint32 spellId : { 8143u, 8145u })
    {
        CHECK(registry.Find<EffectValueHook>(spellId) == NULL);
    }
}

TEST(ShamanTremorTotem_EachOfTheThreeDispelsTakesEveryHolder)
{
    // Charm (effect 0), Fear (effect 1) and Sleep (effect 2) each have the value 1 in the client's data, which the
    // dispel reads as one holder; the totem makes it every holder.
    CHECK_EQ(Shaman::TremorDispelCount(EFFECT_INDEX_0, 1), INT32_MAX);
    CHECK_EQ(Shaman::TremorDispelCount(EFFECT_INDEX_1, 1), INT32_MAX);
    CHECK_EQ(Shaman::TremorDispelCount(EFFECT_INDEX_2, 1), INT32_MAX);
    // Whatever value the effect came with.
    CHECK_EQ(Shaman::TremorDispelCount(EFFECT_INDEX_1, 0), INT32_MAX);
    CHECK_EQ(Shaman::TremorDispelCount(EFFECT_INDEX_1, 7), INT32_MAX);
    // An effect the spell does not have keeps its value.
    CHECK_EQ(Shaman::TremorDispelCount(SpellEffectIndex(MAX_EFFECT_INDEX), 1), int32(1));
}

TEST(ShamanTremorTotem_TheRowSetsTheValueOfEachOfTheThreeEffects)
{
    SpellRowStorage storage;
    SpellEntry const& pulse = SpellRow(storage, TREMOR_TOTEM_EFFECT);
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    BareCreature totem;
    totem.Be(TREMOR_TOTEM_ENTRY, 41);
    for (SpellEffectIndex effect : { EFFECT_INDEX_0, EFFECT_INDEX_1, EFFECT_INDEX_2 })
    {
        int32 value = 1;
        EffectValueContext context(totem, NULL, pulse, effect, value);
        CHECK(game.Dispatch<EffectValueHook>(TREMOR_TOTEM_EFFECT, context).IsContinue());
        CHECK_EQ(value, INT32_MAX);
    }
}
