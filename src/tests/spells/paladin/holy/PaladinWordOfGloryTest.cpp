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

/// Tests of spells/classes/paladin/holy/WordOfGlory.cpp: the two rows it registers, in the game's table and the golden
/// too; the heal of a cast, one charge's value and 0.198 of the attack power for each Holy Power it spent (1, 2 or 3,
/// 3 under Divine Purpose, which the cast's own spend reports), the heal over time's amount for the same charges, and
/// what the pre-hit row does for a paladin with and without Glyph of the Long Word. A cast in play, with the spend of
/// its Holy Power, is scenario 2040's.

#include "TestHarness.h"
#include "SpellHandlerGolden.h"
#include "spells/classes/paladin/holy/WordOfGlory.h"
#include "spells/paladin/PaladinTestHelpers.h"

#include <cstddef>
#include <utility>

using namespace PaladinTests;

namespace
{
    uint32 const kWordOfGlory = 85673;
    uint32 const kGlyphOfTheLongWord = 93466;

    /// Glyph of Word of Glory and the generic modifiers, which are the engine's: no row stands on them.
    uint32 const kGlyphOfWordOfGlory = 54936;

    uint32 const kBothEffects = (1u << EFFECT_INDEX_0) | (1u << EFFECT_INDEX_1);

    /// A paladin with the update fields allocated, who can hold the glyph, and has `attackPower`.
    class Glorious : public BareCreature
    {
        public:
            explicit Glorious(int32 attackPower)
            {
                Be(50249, 3);
                SetInt32Value(UNIT_FIELD_ATTACK_POWER, attackPower);
            }

            /// Puts `holder` in his holder map under `spellId`; the test keeps the holder.
            void HoldAura(uint32 spellId, SpellAuraHolder& holder)
            {
                m_auras.AddHolder(spellId, &holder);
            }
    };

    /// The value the effect-value row leaves at effect `eff` of 85673 for a paladin of `attackPower`, from `value`;
    /// a context built outside a cast spent no Holy Power, so the cast heals one charge.
    int32 ValueAt(SpellHandlerRegistry& registry, int32 attackPower, SpellEffectIndex eff, int32 value)
    {
        Glorious caster(attackPower);
        SpellRowStorage storage;
        SpellEntry const& wordOfGlory = SpellRow(storage, kWordOfGlory);
        EffectValueContext ctx(caster, NULL, wordOfGlory, eff, value);
        CHECK(registry.Dispatch<EffectValueHook>(kWordOfGlory, ctx).IsContinue());
        return value;
    }

    /// The effect mask a unit's hit keeps after the pre-hit row of 85673 cast by `caster`, from both effects.
    uint32 HitEffectsAfterRow(SpellHandlerRegistry& registry, Glorious& caster, BareCreature& hit)
    {
        SpellRowStorage storage;
        uint32 effects = kBothEffects;
        PreHitContext ctx(caster, hit, SpellRow(storage, kWordOfGlory), NULL, &effects);
        CHECK(registry.Dispatch<PreHitHook>(kWordOfGlory, ctx).IsContinue());
        return effects;
    }
}

TEST(PaladinWordOfGlory_TheFileHoldsItsTwoRowsInTheGameAndTheGolden)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Paladin::RegisterWordOfGlory(registry), uint32(2));
    CHECK_EQ(registry.Count(), std::size_t(2));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(EffectValueHook::Key), std::size_t(1));
    CHECK_EQ(registry.CountAt(PreHitHook::Key), std::size_t(1));
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(registry.Find<EffectValueHook>(kWordOfGlory) != NULL);
    CHECK(registry.Find<PreHitHook>(kWordOfGlory) != NULL);
    CHECK(game.Find<EffectValueHook>(kWordOfGlory) == registry.Find<EffectValueHook>(kWordOfGlory));
    CHECK(game.Find<PreHitHook>(kWordOfGlory) == registry.Find<PreHitHook>(kWordOfGlory));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(EffectValueHook::Key), kWordOfGlory)));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(PreHitHook::Key), kWordOfGlory)));

    // Neither glyph holds a row: the glyph of Long Word's -50% on the direct heal and Glyph of Word of Glory's +10% are
    // the engine's spell modifiers, and the glyph's dummy effect is read through the pre-hit row on the spell.
    for (uint32 glyph : { kGlyphOfTheLongWord, kGlyphOfWordOfGlory })
    {
        CHECK(registry.Find<EffectValueHook>(glyph) == NULL);
        CHECK(registry.Find<PreHitHook>(glyph) == NULL);
        CHECK(game.Find<EffectValueHook>(glyph) == NULL);
        CHECK(game.Find<PreHitHook>(glyph) == NULL);
    }
}

TEST(PaladinWordOfGlory_TheChargesAreTheSpentHolyPowerAndAtLeastOne)
{
    // The cast's spend is 1, 2 or 3 (the power its cost took), or 3 under Divine Purpose, which Spell::TakePower sets
    // as the spend; a cast that spent none (a triggered one) heals one charge's worth.
    CHECK_EQ(Paladin::WordOfGloryCharges(0), uint32(1));
    CHECK_EQ(Paladin::WordOfGloryCharges(1), uint32(1));
    CHECK_EQ(Paladin::WordOfGloryCharges(2), uint32(2));
    CHECK_EQ(Paladin::WordOfGloryCharges(3), uint32(3));
}

TEST(PaladinWordOfGlory_TheHealIsOneChargesValueAndAttackPowerTimesTheCharges)
{
    CHECK(Paladin::WORD_OF_GLORY_ATTACK_POWER_SHARE == 0.198f);

    // Attack power 5000 gives 990 a charge (0.198 x 5000) on a value of 2133: 3123 a charge, 3123 x 1, 6246 and 9369.
    CHECK_EQ(Paladin::WordOfGloryHeal(2133, 5000.0f, 1), int32(3123));
    CHECK_EQ(Paladin::WordOfGloryHeal(2133, 5000.0f, 2), int32(6246));
    CHECK_EQ(Paladin::WordOfGloryHeal(2133, 5000.0f, 3), int32(9369));
    // No attack power gives the value alone, charge for charge.
    CHECK_EQ(Paladin::WordOfGloryHeal(2133, 0.0f, 1), int32(2133));
    CHECK_EQ(Paladin::WordOfGloryHeal(2133, 0.0f, 3), int32(6399));
    // The total is truncated, not each charge: 100 and 198.198 is 298.198 a charge, 894.594 for three, 894.
    CHECK_EQ(Paladin::WordOfGloryHeal(100, 1001.0f, 3), int32(894));
    // A cast that spent none heals one charge, as a cast that spent one does.
    CHECK_EQ(Paladin::WordOfGloryHeal(2133, 5000.0f, 0), int32(3123));
}

TEST(PaladinWordOfGlory_TheHealOverTimeIsItsValueTimesTheChargesWithNoAttackPower)
{
    CHECK_EQ(Paladin::WordOfGloryOverTime(356, 1), int32(356));
    CHECK_EQ(Paladin::WordOfGloryOverTime(356, 2), int32(712));
    CHECK_EQ(Paladin::WordOfGloryOverTime(356, 3), int32(1068));
    CHECK_EQ(Paladin::WordOfGloryOverTime(356, 0), int32(356));
}

TEST(PaladinWordOfGlory_TheValueRowTakesTheDirectHealAndTheHealOverTimeAndNoOtherEffect)
{
    SpellHandlerRegistry registry;
    Paladin::RegisterWordOfGlory(registry);

    // Outside a cast the spend is 0: one charge. Effect 0 takes the attack power part (5000 x 0.198 is 990), effect 1
    // keeps its value, and the third effect, which the spell has none of, is left as it is.
    CHECK_EQ(ValueAt(registry, 5000, EFFECT_INDEX_0, 2133), int32(3123));
    CHECK_EQ(ValueAt(registry, 0, EFFECT_INDEX_0, 2133), int32(2133));
    CHECK_EQ(ValueAt(registry, 5000, EFFECT_INDEX_1, 356), int32(356));
    CHECK_EQ(ValueAt(registry, 5000, EFFECT_INDEX_2, 77), int32(77));
}

TEST(PaladinWordOfGlory_WithoutTheGlyphTheHitLosesTheHealOverTimeAndWithItKeepsBothEffects)
{
    SpellHandlerRegistry registry;
    Paladin::RegisterWordOfGlory(registry);
    Glorious paladin(0);
    BareCreature friendUnit;
    friendUnit.Be(50249, 2);

    // No glyph: effect 1 is taken off the hit and effect 0 stays, at the friend and at the paladin himself.
    CHECK_EQ(HitEffectsAfterRow(registry, paladin, friendUnit), uint32(1u << EFFECT_INDEX_0));

    // The glyph on the paladin: both effects stay.
    HolderStorage glyphStorage;
    paladin.HoldAura(kGlyphOfTheLongWord, EmptyHolder(glyphStorage));
    CHECK_EQ(HitEffectsAfterRow(registry, paladin, friendUnit), kBothEffects);

    // Another glyph of the spell is not this one: a paladin who holds Glyph of Word of Glory alone loses the heal over
    // time.
    Glorious other(0);
    HolderStorage otherStorage;
    other.HoldAura(kGlyphOfWordOfGlory, EmptyHolder(otherStorage));
    CHECK_EQ(HitEffectsAfterRow(registry, other, friendUnit), uint32(1u << EFFECT_INDEX_0));
}
