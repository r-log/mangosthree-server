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

/// Tests of spells/classes/paladin/holy/WordOfGlory.cpp: the eight rows it registers (effect value, pre-hit, done,
/// after-hit, launch, after-cast, and the check-proc row of each of Selfless Healer's two ranks), in the game's table
/// and the golden too; the heal of a cast, the whole amount of one
/// charge (its value, 0.198 of the attack power and the engine's spell power share) times the Holy Power the cast
/// spent (1, 2 or 3, 3 under Divine Purpose, which the cast's own spend reports), the heal over time's amount the
/// after-hit row leaves for the same charges, what the effect-value row writes into the cast's word and the done and
/// after-hit rows take out of it, and what the pre-hit row does for a paladin with and without Glyph of the Long Word.
/// A cast in play, with the spend of its Holy Power and the holder on its friend, is scenario 2040's. The launch row
/// takes Divine Purpose off the caster; a cast in play is scenario 2083's. Selfless Healer's done and after-cast rows
/// are tested in PaladinSelflessHealerTest.cpp.

#include "support/TestHarness.h"
#include "support/SpellHandlerGolden.h"
#include "spells/classes/paladin/holy/WordOfGlory.h"
#include "game/spells/classes/paladin/PaladinTestHelpers.h"
#include "spells/hooks/AfterCastHook.h"
#include "spells/hooks/AfterHitHook.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/DamageDoneHook.h"
#include "spells/hooks/EffectValueHook.h"
#include "spells/hooks/LaunchHook.h"
#include "spells/hooks/PreHitHook.h"
#include "entities/unit/UnitAuras.h"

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
                Auras().AddHolder(spellId, &holder);
            }
    };

    /// The value the effect-value row leaves at effect `eff` of 85673 for a paladin of `attackPower`, from `value`, and
    /// the cast's word it leaves in `word`; a context built outside a cast spent no Holy Power, so the cast heals one
    /// charge.
    int32 ValueAt(SpellHandlerRegistry& registry, int32 attackPower, SpellEffectIndex eff, int32 value, int32& word)
    {
        Glorious caster(attackPower);
        SpellRowStorage storage;
        SpellEntry const& wordOfGlory = SpellRow(storage, kWordOfGlory);
        EffectValueContext ctx(caster, NULL, wordOfGlory, eff, value, NULL, &word);
        CHECK(registry.Dispatch<EffectValueHook>(kWordOfGlory, ctx).IsContinue());
        return value;
    }

    /// The done multiplier the done row of 85673 leaves from `done`, for a cast whose word holds `word` (no word at all
    /// when `withWord` is false: a call that passes none).
    float DoneWith(SpellHandlerRegistry& registry, float done, int32 word, bool withWord)
    {
        BareCreature paladin;
        paladin.Be(50249, 3);
        BareCreature friendUnit;
        friendUnit.Be(50249, 2);
        SpellRowStorage storage;
        int32 castWord = word;
        DamageDoneContext ctx(paladin, friendUnit, SpellRow(storage, kWordOfGlory), HEAL, done,
                              withWord ? &castWord : NULL);
        CHECK(registry.Dispatch<DamageDoneHook>(kWordOfGlory, ctx).IsContinue());
        return done;
    }

    /// The amount the engine's done step makes of a heal of `value` with the spell power share `share` and the done
    /// total `done` (UnitCombat::SpellHealingBonusDone: (value + share) x done), before the spell modifiers and the
    /// taken side.
    float EngineHeal(int32 value, int32 share, float done)
    {
        return float(value + share) * done;
    }

    /// The effect-value row's value at effect 0 and the done total the done row leaves from `done`, for a cast that
    /// spent `charges` (the word the row would write is `charges`), as the heal of that cast is reckoned with the spell
    /// power share `share`.
    float HealOfCharges(int32 value, float attackPower, int32 share, float done, int32 charges)
    {
        return EngineHeal(Paladin::WordOfGloryHeal(value, attackPower), share, Paladin::WordOfGloryDone(done, charges));
    }

    /// What the after-hit row does at a hit of 85673 at `friendUnit` by `paladin`, for a cast whose word holds `word`:
    /// it answers Continue. The units hold no holder of the spell cast by the paladin, so nothing is found to change.
    void AfterHit(SpellHandlerRegistry& registry, Glorious& paladin, BareCreature& friendUnit, int32 word)
    {
        SpellRowStorage storage;
        int32 castWord = word;
        AfterHitContext ctx(paladin, friendUnit, SpellRow(storage, kWordOfGlory), 3000, false, 0, 0, true, &castWord);
        CHECK(registry.Dispatch<AfterHitHook>(kWordOfGlory, ctx).IsContinue());
        CHECK_EQ(castWord, word);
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

TEST(PaladinWordOfGlory_TheFileHoldsItsEightRowsInTheGameAndTheGolden)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Paladin::RegisterWordOfGlory(registry), uint32(8));
    CHECK_EQ(registry.Count(), std::size_t(8));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(EffectValueHook::Key), std::size_t(1));
    CHECK_EQ(registry.CountAt(PreHitHook::Key), std::size_t(1));
    CHECK_EQ(registry.CountAt(DamageDoneHook::Key), std::size_t(1));
    CHECK_EQ(registry.CountAt(AfterHitHook::Key), std::size_t(1));
    CHECK_EQ(registry.CountAt(LaunchHook::Key), std::size_t(1));
    CHECK_EQ(registry.CountAt(AfterCastHook::Key), std::size_t(1));
    CHECK_EQ(registry.CountAt(CheckProcHook::Key), std::size_t(2));
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(registry.Find<EffectValueHook>(kWordOfGlory) != NULL);
    CHECK(registry.Find<PreHitHook>(kWordOfGlory) != NULL);
    CHECK(registry.Find<DamageDoneHook>(kWordOfGlory) != NULL);
    CHECK(registry.Find<AfterHitHook>(kWordOfGlory) != NULL);
    CHECK(registry.Find<LaunchHook>(kWordOfGlory) != NULL);
    CHECK(registry.Find<AfterCastHook>(kWordOfGlory) != NULL);
    CHECK(game.Find<EffectValueHook>(kWordOfGlory) == registry.Find<EffectValueHook>(kWordOfGlory));
    CHECK(game.Find<PreHitHook>(kWordOfGlory) == registry.Find<PreHitHook>(kWordOfGlory));
    CHECK(game.Find<DamageDoneHook>(kWordOfGlory) == registry.Find<DamageDoneHook>(kWordOfGlory));
    CHECK(game.Find<AfterHitHook>(kWordOfGlory) == registry.Find<AfterHitHook>(kWordOfGlory));
    CHECK(game.Find<LaunchHook>(kWordOfGlory) == registry.Find<LaunchHook>(kWordOfGlory));
    CHECK(game.Find<AfterCastHook>(kWordOfGlory) == registry.Find<AfterCastHook>(kWordOfGlory));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(EffectValueHook::Key), kWordOfGlory)));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(PreHitHook::Key), kWordOfGlory)));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(DamageDoneHook::Key), kWordOfGlory)));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AfterHitHook::Key), kWordOfGlory)));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(LaunchHook::Key), kWordOfGlory)));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AfterCastHook::Key), kWordOfGlory)));
    for (uint32 rank : { 85803u, 85804u })
    {
        CHECK(registry.Find<CheckProcHook>(rank) != NULL);
        CHECK(game.Find<CheckProcHook>(rank) == registry.Find<CheckProcHook>(rank));
        CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(CheckProcHook::Key), rank)));
    }

    // Neither glyph holds a row: the glyph of Long Word's -50% on the direct heal and Glyph of Word of Glory's +10% are
    // the engine's spell modifiers, and the glyph's dummy effect is read through the pre-hit row on the spell.
    for (uint32 glyph : { kGlyphOfTheLongWord, kGlyphOfWordOfGlory })
    {
        CHECK(registry.Find<EffectValueHook>(glyph) == NULL);
        CHECK(registry.Find<PreHitHook>(glyph) == NULL);
        CHECK(registry.Find<DamageDoneHook>(glyph) == NULL);
        CHECK(registry.Find<AfterHitHook>(glyph) == NULL);
        CHECK(registry.Find<LaunchHook>(glyph) == NULL);
        CHECK(registry.Find<AfterCastHook>(glyph) == NULL);
        CHECK(game.Find<EffectValueHook>(glyph) == NULL);
        CHECK(game.Find<PreHitHook>(glyph) == NULL);
        CHECK(game.Find<DamageDoneHook>(glyph) == NULL);
        CHECK(game.Find<AfterHitHook>(glyph) == NULL);
        CHECK(game.Find<AfterCastHook>(glyph) == NULL);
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

    // The charges of the cast's word: the word the effect-value row wrote, and one for a word nothing wrote (0 or
    // less).
    CHECK_EQ(Paladin::WordOfGloryChargesOf(1), uint32(1));
    CHECK_EQ(Paladin::WordOfGloryChargesOf(3), uint32(3));
    CHECK_EQ(Paladin::WordOfGloryChargesOf(0), uint32(1));
    CHECK_EQ(Paladin::WordOfGloryChargesOf(-4), uint32(1));
}

TEST(PaladinWordOfGlory_OneChargesValueIsTheValueAndAttackPowerTruncated)
{
    CHECK(Paladin::WORD_OF_GLORY_ATTACK_POWER_SHARE == 0.198f);

    // Attack power 5000 gives 990 (0.198 x 5000) on a value of 2133: 3123 for a charge.
    CHECK_EQ(Paladin::WordOfGloryHeal(2133, 5000.0f), int32(3123));
    // No attack power gives the value alone.
    CHECK_EQ(Paladin::WordOfGloryHeal(2133, 0.0f), int32(2133));
    // The charge is truncated: 100 and 198.198 is 298.198, 298.
    CHECK_EQ(Paladin::WordOfGloryHeal(100, 1001.0f), int32(298));
}

TEST(PaladinWordOfGlory_TheDoneTotalTakesTheChargesOfTheCastsWord)
{
    SpellHandlerRegistry registry;
    Paladin::RegisterWordOfGlory(registry);

    // The leaf: the done total times the charges, one charge for a word of 0 or less.
    CHECK(Paladin::WordOfGloryDone(1.0f, 1) == 1.0f);
    CHECK(Paladin::WordOfGloryDone(1.0f, 2) == 2.0f);
    CHECK(Paladin::WordOfGloryDone(1.25f, 3) == 3.75f);
    CHECK(Paladin::WordOfGloryDone(1.25f, 0) == 1.25f);
    CHECK(Paladin::WordOfGloryDone(1.25f, -2) == 1.25f);

    // The row: the cast's word 1, 2 and 3 gives the done total, twice and three times it; a word that holds nothing and
    // a call that passes none (the heal over time's apply, a report of the amount) leave it.
    CHECK(DoneWith(registry, 1.25f, 1, true) == 1.25f);
    CHECK(DoneWith(registry, 1.25f, 2, true) == 2.5f);
    CHECK(DoneWith(registry, 1.25f, 3, true) == 3.75f);
    CHECK(DoneWith(registry, 1.25f, 0, true) == 1.25f);
    CHECK(DoneWith(registry, 1.25f, 3, false) == 1.25f);
}

TEST(PaladinWordOfGlory_ThreeChargesHealThreeTimesOneChargeWithSpellPowerAboveZero)
{
    // The engine's done step takes (value + spell power share) x done total (UnitCombat::SpellHealingBonusDone, the
    // heal effect's stack 1). With the effect-value row leaving one charge's value and the done row taking the charges,
    // a cast of three charges is three times the cast of one, the spell power share counted for each charge: here a
    // value of 2133 with 990 of attack power (3123) and a spell power share of 836 (0.209 of 4000), done total 1.
    int32 const value = 2133;
    float const attackPower = 5000.0f;
    int32 const share = 836;
    float const one = HealOfCharges(value, attackPower, share, 1.0f, 1);
    float const two = HealOfCharges(value, attackPower, share, 1.0f, 2);
    float const three = HealOfCharges(value, attackPower, share, 1.0f, 3);
    CHECK(one == float(3123 + 836));
    CHECK(two == 2.0f * one);
    CHECK(three == 3.0f * one);
    // The share is above 0, and counted once it would be one share short of each extra charge: the old reading,
    // the value times the charges and the share once, is 9369 + 836, which is not three times one charge.
    CHECK(three > float(3 * 3123 + 836));

    // The done percents count once, not for each charge: 25 percent makes the three charges 3 x (one
    // charge at 1.25), and the three charges at 1.25 are 1.25 times the three charges at 1.
    float const oneAt = HealOfCharges(value, attackPower, share, 1.25f, 1);
    float const threeAt = HealOfCharges(value, attackPower, share, 1.25f, 3);
    CHECK(threeAt == 3.0f * oneAt);
    CHECK(threeAt == 1.25f * three);
}

TEST(PaladinWordOfGlory_TheHealOverTimeTheAfterHitRowLeavesIsTheApplysTickTimesTheCharges)
{
    // The amount the apply step made, one tick with the spell power share and the done percents, times the charges of
    // the cast's word: 1, 2 and 3 charges give once, twice and three times the tick; a word nothing wrote is one.
    CHECK_EQ(Paladin::WordOfGloryOverTime(565, 1), int32(565));
    CHECK_EQ(Paladin::WordOfGloryOverTime(565, 2), int32(1130));
    CHECK_EQ(Paladin::WordOfGloryOverTime(565, 3), int32(1695));
    CHECK_EQ(Paladin::WordOfGloryOverTime(565, 0), int32(565));
    CHECK_EQ(Paladin::WordOfGloryOverTime(565, -1), int32(565));

    // With spell power above 0 and a done percent: a tick of 356 and a share of 209 under 1.25 is 706 after the apply
    // step ((356 + 209) x 1.25), and three charges tick 3 x 706, each charge with its share and the percents once; the
    // old reading, the tick times the charges with the share and the percents once for the whole, is not three times
    // one charge: (3 x 356 + 209) x 1.25 is 1596.
    int32 const tick = int32(float(356 + 209) * 1.25f);
    CHECK_EQ(tick, int32(706));
    CHECK_EQ(Paladin::WordOfGloryOverTime(tick, 3), int32(2118));
    CHECK_EQ(Paladin::WordOfGloryOverTime(tick, 3), 3 * Paladin::WordOfGloryOverTime(tick, 1));
    CHECK(Paladin::WordOfGloryOverTime(tick, 3) != int32(float(3 * 356 + 209) * 1.25f));
}

TEST(PaladinWordOfGlory_TheAfterHitRowFindsNoHolderWithoutTheGlyphAndLeavesTheWordAlone)
{
    SpellHandlerRegistry registry;
    Paladin::RegisterWordOfGlory(registry);
    Glorious paladin(0);
    Glorious friendUnit(0);
    friendUnit.Be(50249, 2);

    // A cast made without the glyph leaves no holder of the spell on the friend (the pre-hit row took effect 1 off the
    // hit): at 1, 2 and 3 charges the row finds none, changes nothing and leaves the cast's word as it was. The
    // holder's amount at the hit, with the charges, is scenario 2040's to read.
    for (int32 word : { 0, 1, 2, 3 })
    {
        AfterHit(registry, paladin, friendUnit, word);
        CHECK(friendUnit.Auras().GetSpellAuraHolderMap().empty());
        CHECK(paladin.Auras().GetSpellAuraHolderMap().empty());
    }

    // A holder of the spell with no caster of his (the map keeps it by the spell's id) is not the cast's: it is not
    // found by his guid, and the row leaves the word alone.
    HolderStorage storage;
    friendUnit.HoldAura(kWordOfGlory, EmptyHolder(storage));
    AfterHit(registry, paladin, friendUnit, 3);
}

TEST(PaladinWordOfGlory_TheValueRowLeavesOneChargeAtEffectZeroAndWritesTheChargesIntoTheWord)
{
    SpellHandlerRegistry registry;
    Paladin::RegisterWordOfGlory(registry);

    // Outside a cast the spend is 0: one charge. Effect 0 takes the attack power part (5000 x 0.198 is 990) and writes
    // its charges (1) into the cast's word; effect 1 keeps its value and the word, and the third effect, which the
    // spell has none of, is left as it is.
    int32 word = 0;
    CHECK_EQ(ValueAt(registry, 5000, EFFECT_INDEX_0, 2133, word), int32(3123));
    CHECK_EQ(word, 1);
    word = 0;
    CHECK_EQ(ValueAt(registry, 0, EFFECT_INDEX_0, 2133, word), int32(2133));
    CHECK_EQ(word, 1);
    word = 7;
    // (an aura effect's value is never read by its aura, so the row leaves it: the after-hit row takes the charges)
    CHECK_EQ(ValueAt(registry, 5000, EFFECT_INDEX_1, 356, word), int32(356));
    CHECK_EQ(ValueAt(registry, 5000, EFFECT_INDEX_2, 77, word), int32(77));
    CHECK_EQ(word, 7);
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
