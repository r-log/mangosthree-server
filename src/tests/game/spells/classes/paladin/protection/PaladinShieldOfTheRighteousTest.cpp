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

/// Tests of spells/classes/paladin/protection/ShieldOfTheRighteous.cpp: the three rows it registers (the effect value,
/// the damage done and the launch of Shield of the Righteous, 53600), in the game's table and the golden too; the
/// multiple of its damage for 1 to 3 Holy Power spent (1, 3 and 6) and for a count outside them; the effect-value row
/// writing the cast's word on effect 0 only and leaving the value; and the done row's factor. The damage a cast deals
/// at 1, 2 and 3 Holy Power, the free cast of Divine Purpose and the Holy Power a failed strike keeps are scenarios
/// 2170 to 2173's.

#include "support/TestHarness.h"
#include "support/SpellHandlerGolden.h"
#include "spells/classes/paladin/protection/ShieldOfTheRighteous.h"
#include "game/spells/classes/paladin/PaladinTestHelpers.h"
#include "spells/hooks/DamageDoneHook.h"
#include "spells/hooks/EffectValueHook.h"
#include "spells/hooks/LaunchHook.h"
#include "spells/hooks/OnProcHook.h"

#include <cstddef>
#include <utility>

using namespace PaladinTests;

namespace
{
    // Shield of the Righteous (Spell.dbc): the spell the rows are keyed by.
    uint32 const kShieldOfTheRighteous = 53600;

    // The damage-done row's multiplier for a cast whose word is `word`, from a done multiplier of `done`.
    float DoneWithWord(SpellHandlerRegistry& registry, int32 word, float done)
    {
        BareCreature paladin;
        paladin.Be(50249, 3);
        BareCreature camel;
        SpellRowStorage storage;
        int32 castWord = word;
        DamageDoneContext ctx(paladin, camel, SpellRow(storage, kShieldOfTheRighteous), SPELL_DIRECT_DAMAGE, done,
                              &castWord);
        CHECK(registry.Dispatch<DamageDoneHook>(kShieldOfTheRighteous, ctx).IsContinue());
        CHECK_EQ(castWord, word);
        return done;
    }
}

TEST(PaladinShieldOfTheRighteous_TheFileHoldsItsThreeRowsInTheGameAndTheGolden)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Paladin::RegisterShieldOfTheRighteous(registry), uint32(3));
    CHECK_EQ(registry.Count(), std::size_t(3));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK(registry.Find<EffectValueHook>(kShieldOfTheRighteous) != NULL);
    CHECK(registry.Find<DamageDoneHook>(kShieldOfTheRighteous) != NULL);
    CHECK(registry.Find<LaunchHook>(kShieldOfTheRighteous) != NULL);
    CHECK(SpellHandlerRegistry::Game().Find<EffectValueHook>(kShieldOfTheRighteous) ==
          registry.Find<EffectValueHook>(kShieldOfTheRighteous));
    CHECK(SpellHandlerRegistry::Game().Find<DamageDoneHook>(kShieldOfTheRighteous) ==
          registry.Find<DamageDoneHook>(kShieldOfTheRighteous));
    CHECK(SpellHandlerRegistry::Game().Find<LaunchHook>(kShieldOfTheRighteous) ==
          registry.Find<LaunchHook>(kShieldOfTheRighteous));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(EffectValueHook::Key), kShieldOfTheRighteous)));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(DamageDoneHook::Key), kShieldOfTheRighteous)));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(LaunchHook::Key), kShieldOfTheRighteous)));

    // The spell holds no other hook of this file.
    CHECK(registry.Find<OnProcHook>(kShieldOfTheRighteous) == NULL);
}

TEST(PaladinShieldOfTheRighteous_TheMultipleIs1And3And6ForOneTwoAndThreeHolyPower)
{
    // The spell text: $m1-1 for 1 Holy Power, $m1*3-3 for 2, $m1*6-6 for 3. A count outside them, which a
    // read outside a cast reports (0, or -1 for a word nobody set) or the bar cannot hold, is one.
    CHECK(Paladin::ShieldOfTheRighteousMultiplier(1) == 1.0f);
    CHECK(Paladin::ShieldOfTheRighteousMultiplier(2) == 3.0f);
    CHECK(Paladin::ShieldOfTheRighteousMultiplier(3) == 6.0f);
    for (int32 count : { -1, 0, 4, 99 })
    {
        CHECK(Paladin::ShieldOfTheRighteousMultiplier(count) == 1.0f);
    }
}

TEST(PaladinShieldOfTheRighteous_TheEffectValueRowWritesTheWordOnEffectZeroAndLeavesTheValue)
{
    SpellHandlerRegistry registry;
    Paladin::RegisterShieldOfTheRighteous(registry);
    BareCreature paladin;
    paladin.Be(50249, 3);
    SpellRowStorage storage;
    SpellEntry const& spell = SpellRow(storage, kShieldOfTheRighteous);

    // Outside a cast no Holy Power was spent: effect 0 writes that, 0, into the word the caller holds; the value is the
    // effect's own either way, and another effect leaves the word as it was.
    int32 word = 7;
    int32 value = 609;
    EffectValueContext first(paladin, NULL, spell, EFFECT_INDEX_0, value, NULL, &word);
    CHECK(registry.Dispatch<EffectValueHook>(kShieldOfTheRighteous, first).IsContinue());
    CHECK_EQ(word, 0);
    CHECK_EQ(value, 609);

    word = 7;
    EffectValueContext second(paladin, NULL, spell, EFFECT_INDEX_1, value, NULL, &word);
    CHECK(registry.Dispatch<EffectValueHook>(kShieldOfTheRighteous, second).IsContinue());
    CHECK_EQ(word, 7);
    CHECK_EQ(value, 609);
}

TEST(PaladinShieldOfTheRighteous_TheDoneRowTakesTheMultipleOfTheWordAndKeepsTheWord)
{
    SpellHandlerRegistry registry;
    Paladin::RegisterShieldOfTheRighteous(registry);

    // The word is the Holy Power spent: the done multiplier is multiplied, never replaced.
    CHECK(DoneWithWord(registry, 1, 1.0f) == 1.0f);
    CHECK(DoneWithWord(registry, 2, 1.0f) == 3.0f);
    CHECK(DoneWithWord(registry, 3, 1.0f) == 6.0f);
    CHECK(DoneWithWord(registry, 3, 1.5f) == 9.0f);
    CHECK(DoneWithWord(registry, 0, 1.5f) == 1.5f);
}
