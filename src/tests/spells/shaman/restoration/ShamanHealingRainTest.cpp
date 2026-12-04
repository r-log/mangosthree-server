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

/// Tests of spells/classes/shaman/restoration/HealingRain.cpp: the two rows it registers (the tick and the launch), in the
/// game's table too, what the tick does for an effect that is none of its and for a caster with no area standing, and
/// what the launch does for a caster with no Focused Insight (it casts nothing and holds nothing). Scenario 1662 records
/// the heals of the area in play and scenario 1724 the carrier the launch puts on a shaman who holds the buff.

#include "TestHarness.h"
#include "spells/classes/shaman/restoration/HealingRain.h"
#include "spells/SpellScriptHooks.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/shaman/ShamanTestHelpers.h"

#include <cstddef>

using namespace ShamanTests;

namespace
{
    uint32 const HEALING_RAIN = 73920;
    uint32 const HEALING_RAIN_HEAL = 73921;
}

TEST(ShamanHealingRain_TheFileHoldsItsTwoRowsInTheGame)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Shaman::RegisterHealingRain(registry), uint32(2));
    CHECK_EQ(registry.Count(), std::size_t(2));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(PeriodicTickHook::Key), std::size_t(1));
    CHECK_EQ(registry.CountAt(LaunchHook::Key), std::size_t(1));
    CHECK(registry.Find<PeriodicTickHook>(HEALING_RAIN) != NULL);
    CHECK(registry.Find<LaunchHook>(HEALING_RAIN) != NULL);
    // The heal has no row: it is the spell the tick casts.
    CHECK(registry.Find<PeriodicTickHook>(HEALING_RAIN_HEAL) == NULL);
    CHECK(registry.Find<LaunchHook>(HEALING_RAIN_HEAL) == NULL);
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(game.Find<PeriodicTickHook>(HEALING_RAIN) == registry.Find<PeriodicTickHook>(HEALING_RAIN));
    CHECK(game.Find<LaunchHook>(HEALING_RAIN) == registry.Find<LaunchHook>(HEALING_RAIN));
}

TEST(ShamanHealingRain_TheRowLeavesOtherEffectsAndACasterWithNoAreaAlone)
{
    SpellRowStorage storage;
    SpellEntry const& rain = SpellRow(storage, HEALING_RAIN);
    BareCreature shaman;
    shaman.Be(50249, 1);
    HolderStorage holderStorage;
    SpellAuraHolder& holder = EmptyHolder(holderStorage);
    uint32 amount = 0;
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();

    // Effect 0, the area's own aura, is not the tick.
    PeriodicTickContext first(shaman, &shaman, rain, EFFECT_INDEX_0, AuraHandle(holder), amount, true);
    CHECK(game.Dispatch<PeriodicTickHook>(HEALING_RAIN, first).IsContinue());
    // No caster: the engine's tick goes on.
    PeriodicTickContext noCaster(shaman, NULL, rain, EFFECT_INDEX_1, AuraHandle(holder), amount, true);
    CHECK(game.Dispatch<PeriodicTickHook>(HEALING_RAIN, noCaster).IsContinue());
    // A caster with no area standing: the tick is the script's and casts nothing.
    PeriodicTickContext noArea(shaman, &shaman, rain, EFFECT_INDEX_1, AuraHandle(holder), amount, true);
    CHECK(game.Dispatch<PeriodicTickHook>(HEALING_RAIN, noArea).IsReturn());
}

TEST(ShamanHealingRain_TheLaunchRowCastsNothingForACasterWithNoFocusedInsight)
{
    // A shaman who holds no buff 77800 gets no carrier: the row takes off a carrier of his own (none is held), reads no
    // percent and casts nothing, so a plain Healing Rain launched after a Focused Insight one heals plainly.
    SpellHandlerRegistry registry;
    Shaman::RegisterHealingRain(registry);
    BareCreature shaman;
    shaman.Be(50249, 3);
    SpellRowStorage storage;
    SpellEntry const& rain = SpellRow(storage, HEALING_RAIN);
    LaunchContext ctx(shaman, rain, 2000);
    CHECK(registry.Dispatch<LaunchHook>(HEALING_RAIN, ctx).IsContinue());
    CHECK(shaman.GetSpellAuraHolderMap().empty());
}
