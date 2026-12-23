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

/// Tests of the mage's Conjure Refreshment, the script of spells/classes/mage/arcane/ConjureRefreshment.cpp:
/// its leaf and its row at the hook it registers it on.

#include "support/TestHarness.h"
#include "support/SpellHandlerGolden.h"
#include "spells/classes/mage/Mage.h"
#include "spells/classes/mage/arcane/ConjureRefreshment.h"
#include "game/spells/classes/mage/MageTestHelpers.h"
#include "spells/hooks/DummyEffectHook.h"

#include <cstddef>
#include <utility>

using namespace MageTests;

TEST(MageScripts_ConjureRefreshmentConjuresTheFoodTheTargetsLevelCallsFor)
{
    struct LevelFood
    {
        uint32 level;
        uint32 item;
    };
    LevelFood const cases[] =
    {
        { 1, 65500 },   { 43, 65500 },  // Conjured Mana Cookie
        { 44, 65515 },  { 53, 65515 },  // Brownie
        { 54, 65516 },  { 63, 65516 },  // Cupcake
        { 64, 65517 },                  // Lollipop
        { 65, 34062 },  { 73, 34062 },  // Biscuit
        { 74, 43518 },  { 79, 43518 },  // Pie
        { 80, 43523 },  { 84, 43523 },  // Strudel
        { 85, 65499 },  { 100, 65499 }, // Cake
    };
    for (LevelFood const& food : cases)
    {
        CHECK_EQ(Mage::ConjuredRefreshmentFor(food.level), food.item);
    }
}

TEST(MageScripts_ConjureRefreshmentRunsOnTheDummyEffectHookAndMakesNothingWithoutACast)
{
    SpellHandlerRegistry registry;
    RegisterMageScripts(registry);
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(registry.Find<DummyEffectHook>(42955) != NULL);
    CHECK(game.Find<DummyEffectHook>(42955) == registry.Find<DummyEffectHook>(42955));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(DummyEffectHook::Key), uint32(42955))));

    // With no unit target the effect ends with nothing changed (the old row read the target's level without one).
    BareCreature caster;
    SpellRowStorage row;
    int32 value = 0;
    int32 word = 0;
    DummyEffectContext none(caster, NULL, NULL, NULL, SpellRow(row, 42955), EFFECT_INDEX_0, value, ObjectGuid(), NULL,
                            word);
    SpellHandlerOutcome<void> noTarget = registry.Dispatch<DummyEffectHook>(42955, none);
    CHECK(noTarget.IsReturn());
    CHECK_EQ(value, int32(0));

    // With a target the stack is set to 20 and the effect ends; the item is made through the cast's own item effect, and
    // a context built outside a cast has none, so nothing is made here (scenario 1486 reads the 20 Conjured Mana Cakes).
    BareCreature target;
    target.SetUInt32Value(UNIT_FIELD_LEVEL, 85);
    DummyEffectContext aimed(caster, &target, NULL, NULL, SpellRow(row, 42955), EFFECT_INDEX_0, value, ObjectGuid(),
                             &target, word);
    SpellHandlerOutcome<void> outcome = registry.Dispatch<DummyEffectHook>(42955, aimed);
    CHECK(outcome.IsReturn());
    CHECK(!outcome.IsContinue());
    CHECK_EQ(value, int32(20));
    CHECK_EQ(word, int32(0));
    CHECK(target.Auras().GetSpellAuraHolderMap().empty());
    CHECK(caster.Auras().GetSpellAuraHolderMap().empty());
}
