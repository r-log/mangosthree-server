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

/// Tests of spells/classes/shaman/elemental/FireNova.cpp: the three rows it registers, in the game's table too; the filter
/// that keeps the enemies holding the shaman's Flame Shock; the filter that drops the emitting unit from its wave; and what the
/// rows do for effects that are none of theirs. Scenario 1660 records the waves of three Flame-Shocked Camels in play.

#include "support/TestHarness.h"
#include "spells/classes/shaman/elemental/FireNova.h"
#include "spells/hooks/DummyEffectHook.h"
#include "spells/hooks/SelectTargetsHook.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "game/spells/classes/shaman/ShamanTestHelpers.h"

#include <cstddef>
#include <list>

using namespace ShamanTests;

namespace
{
    uint32 const FIRE_NOVA = 1535;
    uint32 const FIRE_NOVA_WAVE = 8349;
}

TEST(ShamanFireNova_TheFileHoldsItsThreeRowsInTheGame)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Shaman::RegisterFireNova(registry), uint32(3));
    CHECK_EQ(registry.Count(), std::size_t(3));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(SelectTargetsHook::Key), std::size_t(2));
    CHECK_EQ(registry.CountAt(DummyEffectHook::Key), std::size_t(1));
    CHECK(registry.Find<SelectTargetsHook>(FIRE_NOVA) != NULL);
    CHECK(registry.Find<DummyEffectHook>(FIRE_NOVA) != NULL);
    CHECK(registry.Find<SelectTargetsHook>(FIRE_NOVA_WAVE) != NULL);
    // The wave has no dummy row: its own dummy effects do nothing.
    CHECK(registry.Find<DummyEffectHook>(FIRE_NOVA_WAVE) == NULL);
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(game.Find<SelectTargetsHook>(FIRE_NOVA) == registry.Find<SelectTargetsHook>(FIRE_NOVA));
    CHECK(game.Find<DummyEffectHook>(FIRE_NOVA) == registry.Find<DummyEffectHook>(FIRE_NOVA));
    CHECK(game.Find<SelectTargetsHook>(FIRE_NOVA_WAVE) == registry.Find<SelectTargetsHook>(FIRE_NOVA_WAVE));
}

TEST(ShamanFireNova_TheEnemiesHoldingNoFlameShockOfHisGo)
{
    BareCreature shaman;
    shaman.Be(50249, 1);
    BareCreature first;
    first.Be(50249, 2);
    BareCreature second;
    second.Be(50249, 3);

    // Neither holds a Flame Shock, and an empty slot of the list holds none: the list ends empty.
    std::list<Unit*> targets = { &first, NULL, &second };
    Shaman::KeepFlameShocked(targets, shaman.GetObjectGuid());
    CHECK(targets.empty());

    // An empty list stays empty.
    Shaman::KeepFlameShocked(targets, shaman.GetObjectGuid());
    CHECK(targets.empty());
}

TEST(ShamanFireNova_TheWaveLeavesOutTheUnitItComesFrom)
{
    BareCreature a;
    a.Be(50249, 2);
    BareCreature b;
    b.Be(50249, 3);
    BareCreature c;
    c.Be(50249, 4);

    std::list<Unit*> targets = { &a, &b, &c };
    Shaman::DropEmitter(targets, &b);
    CHECK_EQ(targets.size(), std::size_t(2));
    CHECK(targets.front() == &a);
    CHECK(targets.back() == &c);

    // Nothing for a unit that is not in the list, and nothing for no emitter.
    Shaman::DropEmitter(targets, &b);
    CHECK_EQ(targets.size(), std::size_t(2));
    Shaman::DropEmitter(targets, NULL);
    CHECK_EQ(targets.size(), std::size_t(2));
}

TEST(ShamanFireNova_TheRowsLeaveTheEffectsThatAreNoneOfTheirsAlone)
{
    SpellRowStorage novaStorage;
    SpellEntry const& nova = SpellRow(novaStorage, FIRE_NOVA);
    SpellRowStorage waveStorage;
    SpellEntry const& wave = SpellRow(waveStorage, FIRE_NOVA_WAVE);
    BareCreature shaman;
    shaman.Be(50249, 1);
    BareCreature a;
    a.Be(50249, 2);
    BareCreature b;
    b.Be(50249, 3);
    uint32 maxTargets = 0;
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();

    // Fire Nova's effect 0 takes out the units that hold no Flame Shock of his; no other effect does.
    std::list<Unit*> list = { &a, &b };
    SelectTargetsContext onEffect0(shaman, nova, EFFECT_INDEX_0, 15, list, maxTargets, NULL);
    CHECK(game.Dispatch<SelectTargetsHook>(FIRE_NOVA, onEffect0).IsContinue());
    CHECK(list.empty());
    list = { &a, &b };
    SelectTargetsContext onEffect1(shaman, nova, EFFECT_INDEX_1, 15, list, maxTargets, NULL);
    CHECK(game.Dispatch<SelectTargetsHook>(FIRE_NOVA, onEffect1).IsContinue());
    CHECK_EQ(list.size(), std::size_t(2));

    // The wave's effect 1 takes out its unit target; effect 0 and 2 keep every unit.
    list = { &a, &b };
    SelectTargetsContext waveEffect1(shaman, wave, EFFECT_INDEX_1, 16, list, maxTargets, &a);
    CHECK(game.Dispatch<SelectTargetsHook>(FIRE_NOVA_WAVE, waveEffect1).IsContinue());
    CHECK_EQ(list.size(), std::size_t(1));
    CHECK(list.front() == &b);
    list = { &a, &b };
    SelectTargetsContext waveEffect2(shaman, wave, EFFECT_INDEX_2, 16, list, maxTargets, &a);
    CHECK(game.Dispatch<SelectTargetsHook>(FIRE_NOVA_WAVE, waveEffect2).IsContinue());
    CHECK_EQ(list.size(), std::size_t(2));

    // The dummy row casts nothing for no target and for an effect that is not effect 0.
    int32 value = 0;
    int32 word = 0;
    DummyEffectContext noTarget(shaman, NULL, NULL, NULL, nova, EFFECT_INDEX_0, value, ObjectGuid(), NULL, word);
    CHECK(game.Dispatch<DummyEffectHook>(FIRE_NOVA, noTarget).IsContinue());
    DummyEffectContext second(shaman, &a, NULL, NULL, nova, EFFECT_INDEX_1, value, ObjectGuid(), &a, word);
    CHECK(game.Dispatch<DummyEffectHook>(FIRE_NOVA, second).IsContinue());
}
