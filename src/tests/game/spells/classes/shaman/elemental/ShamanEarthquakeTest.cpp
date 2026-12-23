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

/// Tests of spells/classes/shaman/elemental/Earthquake.cpp: the two rows it registers, in the game's table too; the gate of
/// the knock-down's roll; and what the rows do for effects that are none of theirs, and for a caster with no area standing.
/// Scenario 1661 records the shakes and their knock-downs in play.

#include "support/TestHarness.h"
#include "spells/classes/shaman/elemental/Earthquake.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/DummyEffectHook.h"
#include "spells/hooks/PeriodicTickHook.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "game/spells/classes/shaman/ShamanTestHelpers.h"

#include <cstddef>

using namespace ShamanTests;

namespace
{
    uint32 const EARTHQUAKE = 61882;
    uint32 const EARTHQUAKE_SHAKE = 77478;
}

TEST(ShamanEarthquake_TheFileHoldsItsTwoRowsInTheGame)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Shaman::RegisterEarthquake(registry), uint32(2));
    CHECK_EQ(registry.Count(), std::size_t(2));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(PeriodicTickHook::Key), std::size_t(1));
    CHECK_EQ(registry.CountAt(DummyEffectHook::Key), std::size_t(1));
    CHECK(registry.Find<PeriodicTickHook>(EARTHQUAKE) != NULL);
    CHECK(registry.Find<DummyEffectHook>(EARTHQUAKE_SHAKE) != NULL);
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(game.Find<PeriodicTickHook>(EARTHQUAKE) == registry.Find<PeriodicTickHook>(EARTHQUAKE));
    CHECK(game.Find<DummyEffectHook>(EARTHQUAKE_SHAKE) == registry.Find<DummyEffectHook>(EARTHQUAKE_SHAKE));
}

TEST(ShamanEarthquake_TheKnockDownRollIsBelowTheChance)
{
    // 10 percent: the rolls 0 to 9 knock down, 10 to 99 do not.
    for (int32 roll = 0; roll < 10; ++roll)
    {
        CHECK(Shaman::EarthquakeKnocks(10, roll));
    }
    for (int32 roll = 10; roll < 100; ++roll)
    {
        CHECK(!Shaman::EarthquakeKnocks(10, roll));
    }
    // No chance never knocks down, and the whole chance always does.
    for (int32 roll : { 0, 50, 99 })
    {
        CHECK(!Shaman::EarthquakeKnocks(0, roll));
        CHECK(!Shaman::EarthquakeKnocks(-5, roll));
        CHECK(Shaman::EarthquakeKnocks(100, roll));
    }
}

TEST(ShamanEarthquake_TheRowsLeaveOtherEffectsAndACasterWithNoAreaAlone)
{
    SpellRowStorage quakeStorage;
    SpellEntry const& quake = SpellRow(quakeStorage, EARTHQUAKE);
    SpellRowStorage shakeStorage;
    SpellEntry const& shake = SpellRow(shakeStorage, EARTHQUAKE_SHAKE);
    BareCreature shaman;
    shaman.Be(50249, 1);
    BareCreature target;
    target.Be(50249, 2);
    HolderStorage holderStorage;
    SpellAuraHolder& holder = EmptyHolder(holderStorage);
    uint32 amount = 0;
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();

    // Effect 0, the area's own aura, never ticks here: the row is effect 1's.
    PeriodicTickContext first(shaman, &shaman, quake, EFFECT_INDEX_0, AuraHandle(holder), amount, true);
    CHECK(game.Dispatch<PeriodicTickHook>(EARTHQUAKE, first).IsContinue());
    // No caster: nothing to cast, the engine's tick goes on.
    PeriodicTickContext noCaster(shaman, NULL, quake, EFFECT_INDEX_1, AuraHandle(holder), amount, true);
    CHECK(game.Dispatch<PeriodicTickHook>(EARTHQUAKE, noCaster).IsContinue());
    // A caster with no area standing: the tick is the script's and casts nothing.
    PeriodicTickContext noArea(shaman, &shaman, quake, EFFECT_INDEX_1, AuraHandle(holder), amount, true);
    CHECK(game.Dispatch<PeriodicTickHook>(EARTHQUAKE, noArea).IsReturn());

    // The shake's effect 0 is its damage: the row is effect 1's, and it needs a target.
    int32 value = 10;
    int32 word = 0;
    DummyEffectContext damage(shaman, &target, NULL, NULL, shake, EFFECT_INDEX_0, value, ObjectGuid(), &target, word);
    CHECK(game.Dispatch<DummyEffectHook>(EARTHQUAKE_SHAKE, damage).IsContinue());
    DummyEffectContext noTarget(shaman, NULL, NULL, NULL, shake, EFFECT_INDEX_1, value, ObjectGuid(), NULL, word);
    CHECK(game.Dispatch<DummyEffectHook>(EARTHQUAKE_SHAKE, noTarget).IsContinue());
    CHECK_EQ(value, int32(10));
}
