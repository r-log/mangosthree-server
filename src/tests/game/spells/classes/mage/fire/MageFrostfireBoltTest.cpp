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

/// Tests of the mage's Frostfire Bolt, the script of spells/classes/mage/fire/FrostfireBolt.cpp:
/// its leaves and its rows at the hooks it registers them on, as the client's data holds the spells
/// they name.

#include "support/TestHarness.h"
#include "support/SpellHandlerGolden.h"
#include "spells/classes/mage/Mage.h"
#include "spells/classes/mage/fire/FrostfireBolt.h"
#include "spells/classes/mage/fire/FireShared.h"
#include "game/spells/classes/mage/MageTestHelpers.h"
#include "spells/hooks/AfterHitHook.h"
#include "spells/hooks/AuraApplyHook.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/PreHitHook.h"

#include <cstddef>

using namespace MageTests;

namespace
{
    const uint32 kFrostfireBolt = 44614;

    const uint32 kThreeAuraSpell = 94261;
    const uint32 kSlowAuraSpell = 94262;

    // A holder of `spell` on `target`, made through its constructor with no caster, so its caster's guid is the
    // target's, with an aura made through CreateAura at every effect the spell has, of the effect's base points.
    SpellAuraHolder* AuraHolder(SpellEntry const* spell, Unit& target)
    {
        SpellAuraHolder* holder = new SpellAuraHolder(spell, &target, NULL, NULL, NULL);
        for (int32 eff = 0; eff < MAX_EFFECT_INDEX; ++eff)
        {
            SpellEffectEntry const* row = spell->GetSpellEffect(SpellEffectIndex(eff));
            if (!row)
            {
                continue;
            }
            int32 basePoints = row->EffectBasePoints;
            holder->AddAura(CreateAura(spell, SpellEffectIndex(eff), &basePoints, holder, &target), SpellEffectIndex(eff));
        }
        return holder;
    }

    // Which effects of `holder` hold an aura, as a mask of the effect indexes.
    uint32 EffectsHeld(SpellAuraHolder const& holder)
    {
        uint32 mask = 0;
        for (int32 eff = 0; eff < MAX_EFFECT_INDEX; ++eff)
        {
            mask |= holder.GetAuraByEffectIndex(SpellEffectIndex(eff)) ? 1u << eff : 0u;
        }
        return mask;
    }

    const uint32 kPeriodicSpell = 94263;
    const int32 kGlyphPercent = 3;

    struct StoredPeriodic
    {
        ServerSpell spell;
    };

    // Puts `spellId` into the stores once with a periodic damage aura at effect 0 every 3000 ms; no other test reads it.
    SpellEntry const* StorePeriodic(StoredPeriodic& rows, uint32 spellId)
    {
        if (rows.spell.Entry().ID == spellId)
        {
            return &rows.spell.Entry();
        }
        rows.spell.Entry().ID = spellId;
        rows.spell.Entry().AttributesExF = SPELL_ATTR_EX6_NO_DMG_MODS;  // no bonus to read off a bare creature
        rows.spell.effect.SpellID = spellId;
        rows.spell.effect.EffectIndex = EFFECT_INDEX_0;
        rows.spell.effect.Effect = SPELL_EFFECT_APPLY_AURA;
        rows.spell.effect.EffectAura = SPELL_AURA_PERIODIC_DAMAGE;
        rows.spell.effect.EffectAuraPeriod = 3000;
        rows.spell.effect.ImplicitTarget_0 = TARGET_CHAIN_DAMAGE;
        sSpellStore.SetEntry(spellId, &rows.spell.Entry());
        AddSpellEffectEntry(&rows.spell.effect);
        return &rows.spell.Entry();
    }
}

TEST(MageScripts_FrostfireGlyphTickIsTheStacksShareOfTheHitWithMastery)
{
    // 3% of a 3000 hit over four ticks: 90 / 4 = 22 a tick for one stack, 66 for three.
    CHECK_EQ(Mage::FrostfireGlyphTick(3000, 3, 4, 1, 1.0f), int32(22));
    CHECK_EQ(Mage::FrostfireGlyphTick(3000, 3, 4, 3, 1.0f), int32(66));

    // A holder that ticks five times in its time left (a hasted one): 90 / 5 = 18 a tick, 54 for three stacks.
    CHECK_EQ(Mage::FrostfireGlyphTick(3000, 3, 5, 3, 1.0f), int32(54));

    // Flashburn's 22.4% at 8 mastery points: 66 x 1.224 = 80.78, truncated.
    CHECK_EQ(Mage::FrostfireGlyphTick(3000, 3, 4, 3, 1.224f), int32(80));

    // A share below one point a tick deals nothing, and so do no hit and no tick.
    CHECK_EQ(Mage::FrostfireGlyphTick(100, 3, 4, 3, 1.0f), int32(0));
    CHECK_EQ(Mage::FrostfireGlyphTick(0, 3, 4, 1, 1.0f), int32(0));
    CHECK_EQ(Mage::FrostfireGlyphTick(3000, 3, 0, 1, 1.0f), int32(0));
}

TEST(MageScripts_FrostfireGlyphShareLeavesOutMoltenFurySoEachTickTakesItOnce)
{
    // A 3000 hit that Molten Fury's third rank raised by 12% at a target under 35% health deals 3360; the share is
    // taken from the 3000 before it, the nearest whole hit, and from 3000 itself, Molten Fury's first rank's 3120 and
    // no bonus at all.
    CHECK_EQ(Mage::ShareBase(3360, 1.12f), uint32(3000));
    CHECK_EQ(Mage::ShareBase(3120, 1.04f), uint32(3000));
    CHECK_EQ(Mage::ShareBase(3000, 1.0f), uint32(3000));
    CHECK_EQ(Mage::ShareBase(0, 1.12f), uint32(0));
    CHECK_EQ(Mage::ShareBase(3000, 0.0f), uint32(3000));

    // At 30% health the tick takes the 12% once, as Aura::PeriodicTick multiplies it: one stack int(22 x 1.12) = 24,
    // three int(66 x 1.12) = 73. A share taken from the raised 3360 would tick int(25 x 1.12) = 28 and int(75 x 1.12)
    // = 84, the bonus twice.
    float const moltenFury = 1.12f;
    int32 const oneStack = Mage::FrostfireGlyphTick(Mage::ShareBase(3360, moltenFury), 3, 4, 1, 1.0f);
    int32 const threeStacks = Mage::FrostfireGlyphTick(Mage::ShareBase(3360, moltenFury), 3, 4, 3, 1.0f);
    CHECK_EQ(oneStack, int32(22));
    CHECK_EQ(threeStacks, int32(66));
    CHECK_EQ(uint32(uint32(oneStack) * moltenFury), uint32(24));
    CHECK_EQ(uint32(uint32(threeStacks) * moltenFury), uint32(73));
    CHECK_EQ(uint32(uint32(Mage::FrostfireGlyphTick(3360, 3, 4, 1, 1.0f)) * moltenFury), uint32(28));
    CHECK_EQ(uint32(uint32(Mage::FrostfireGlyphTick(3360, 3, 4, 3, 1.0f)) * moltenFury), uint32(84));
}

TEST(MageScripts_FrostfireBoltsApplyTakesTheSlowOffWithTheGlyphAndTheDamageOffWithout)
{
    SpellHandlerRegistry registry;
    RegisterMageScripts(registry);
    static StoredAuras rows;
    SpellEntry const* spell = StoreAuras(rows, kThreeAuraSpell, MAX_EFFECT_INDEX, 5);
    SpellRowStorage row;
    BareCreature target;

    // A caster with Glyph of Frostfire: the holder loses the slow, effect 0, and keeps effects 1 and 2. The caster is a
    // creature, so Pyromaniac counts nothing, and the holder's boosts still run.
    BareCreature glyphed;
    HolderStorage glyph;
    glyphed.HoldAura(kGlyphOfFrostfire, EmptyHolder(glyph));
    SpellAuraHolder* withGlyph = AuraHolder(spell, target);
    AuraApplyContext glyphedApply(target, &glyphed, SpellRow(row, kFrostfireBolt), AuraHandle(*withGlyph), true);
    CHECK(registry.Dispatch<AuraApplyHook>(kFrostfireBolt, glyphedApply).IsContinue());
    CHECK_EQ(EffectsHeld(*withGlyph), uint32(0x6));
    delete withGlyph;

    // A caster without it: the holder loses the periodic damage, effect 2, and keeps the slow.
    BareCreature plain;
    // A holder that keeps its slow keeps its time.
    SpellAuraHolder* withoutGlyph = AuraHolder(spell, target);
    withoutGlyph->SetAuraDuration(9000);
    AuraApplyContext plainApply(target, &plain, SpellRow(row, kFrostfireBolt), AuraHandle(*withoutGlyph), true);
    CHECK(registry.Dispatch<AuraApplyHook>(kFrostfireBolt, plainApply).IsContinue());
    CHECK_EQ(EffectsHeld(*withoutGlyph), uint32(0x3));
    CHECK_EQ(withoutGlyph->GetAuraDuration(), int32(9000));
    delete withoutGlyph;

    // An apply whose caster cannot be found takes nothing off and caps nothing, at the add and before it.
    SpellAuraHolder* untouched = AuraHolder(spell, target);
    AuraApplyContext noCaster(target, NULL, SpellRow(row, kFrostfireBolt), AuraHandle(*untouched), true);
    CHECK(registry.Dispatch<AuraApplyHook>(kFrostfireBolt, noCaster).IsContinue());
    AuraApplyContext noCasterBefore(target, NULL, SpellRow(row, kFrostfireBolt), AuraHandle(*untouched), false);
    CHECK(registry.Dispatch<AuraApplyHook>(kFrostfireBolt, noCasterBefore).IsContinue());
    CHECK_EQ(EffectsHeld(*untouched), uint32(0x7));
    CHECK_EQ(untouched->GetStackCap(), uint32(0));
    delete untouched;
    CHECK(target.Auras().GetSpellAuraHolderMap().empty());
}

TEST(MageScripts_FrostfireBoltsCallBeforeTheAddTakesTheGlyphedSlowOffAndCapsTheUnglyphedStack)
{
    SpellHandlerRegistry registry;
    RegisterMageScripts(registry);
    static StoredAuras rows;
    SpellEntry const* spell = StoreAuras(rows, kThreeAuraSpell, MAX_EFFECT_INDEX, 5);
    SpellRowStorage row;
    BareCreature target;

    // The call before the add, with the holder not on its target. A caster with Glyph of Frostfire: the holder loses
    // the slow, effect 0, there, so the stacking checks never see a slow of his; its stack keeps the spell's limit.
    BareCreature glyphed;
    HolderStorage glyph;
    glyphed.HoldAura(kGlyphOfFrostfire, EmptyHolder(glyph));
    SpellAuraHolder* withGlyph = AuraHolder(spell, target);
    AuraApplyContext glyphedBefore(target, &glyphed, SpellRow(row, kFrostfireBolt), AuraHandle(*withGlyph), false);
    CHECK(registry.Dispatch<AuraApplyHook>(kFrostfireBolt, glyphedBefore).IsContinue());
    CHECK_EQ(EffectsHeld(*withGlyph), uint32(0x6));
    CHECK_EQ(withGlyph->GetStackCap(), uint32(0));

    // The call at the add then finds no slow to take: the holder keeps effects 1 and 2.
    AuraApplyContext glyphedApply(target, &glyphed, SpellRow(row, kFrostfireBolt), AuraHandle(*withGlyph), true);
    CHECK(registry.Dispatch<AuraApplyHook>(kFrostfireBolt, glyphedApply).IsContinue());
    CHECK_EQ(EffectsHeld(*withGlyph), uint32(0x6));
    delete withGlyph;

    // A caster without it: the holder keeps its three effects until the add, and its stack is capped at one, so his
    // own re-cast refreshes it instead of adding a stack.
    BareCreature plain;
    SpellAuraHolder* withoutGlyph = AuraHolder(spell, target);
    AuraApplyContext plainBefore(target, &plain, SpellRow(row, kFrostfireBolt), AuraHandle(*withoutGlyph), false);
    CHECK(registry.Dispatch<AuraApplyHook>(kFrostfireBolt, plainBefore).IsContinue());
    CHECK_EQ(EffectsHeld(*withoutGlyph), uint32(0x7));
    CHECK_EQ(withoutGlyph->GetStackCap(), uint32(1));
    delete withoutGlyph;
    CHECK(target.Auras().GetSpellAuraHolderMap().empty());
}

TEST(MageScripts_FrostfireBoltsHitPutsNoPeriodicEffectOnWithoutTheGlyph)
{
    SpellHandlerRegistry registry;
    RegisterMageScripts(registry);
    SpellRowStorage row;
    BareCreature target;

    // Without the glyph the hit drops effect 2, so a target that refuses the slow gets no holder of the bolt.
    BareCreature plain;
    uint32 effects = 0x7;
    PreHitContext plainHit(plain, target, SpellRow(row, kFrostfireBolt), NULL, &effects);
    registry.Dispatch<PreHitHook>(kFrostfireBolt, plainHit);
    CHECK_EQ(effects, uint32(0x3));

    // With it the hit keeps its three effects.
    BareCreature glyphed;
    HolderStorage glyph;
    glyphed.HoldAura(kGlyphOfFrostfire, EmptyHolder(glyph));
    effects = 0x7;
    PreHitContext glyphedHit(glyphed, target, SpellRow(row, kFrostfireBolt), NULL, &effects);
    registry.Dispatch<PreHitHook>(kFrostfireBolt, glyphedHit);
    CHECK_EQ(effects, uint32(0x7));
}

TEST(MageScripts_FrostfireBoltsHolderWithoutASlowRunsOut)
{
    SpellHandlerRegistry registry;
    RegisterMageScripts(registry);
    static StoredAuras rows;
    SpellEntry const* spell = StoreAuras(rows, kThreeAuraSpell, MAX_EFFECT_INDEX, 5);
    SpellRowStorage row;
    BareCreature target;
    BareCreature plain;
    BareCreature glyphed;
    HolderStorage glyph;
    glyphed.HoldAura(kGlyphOfFrostfire, EmptyHolder(glyph));

    // A target immune to the slow: the holder reaches the hook with effect 2 alone. Without the glyph that last effect
    // is not removed, and the holder is left with no time, so the unit removes it as expired with no tick, and
    // Pyromaniac and Combustion pass over it.
    SpellAuraHolder* immune = HolderWithOneAura(spell, target, EFFECT_INDEX_2, 5);
    immune->SetAuraDuration(9000);
    AuraApplyContext plainApply(target, &plain, SpellRow(row, kFrostfireBolt), AuraHandle(*immune), true);
    CHECK(registry.Dispatch<AuraApplyHook>(kFrostfireBolt, plainApply).IsContinue());
    CHECK_EQ(EffectsHeld(*immune), uint32(0x4));
    CHECK_EQ(immune->GetAuraDuration(), int32(0));

    // The after-hit takes the time again when the holder was given it back.
    immune->SetAuraDuration(9000);
    AfterHitContext plainHit(plain, target, SpellRow(row, kFrostfireBolt), 3000, false, 0, 0, false);
    target.HoldAura(kFrostfireBolt, *immune);
    CHECK(registry.Dispatch<AfterHitHook>(kFrostfireBolt, plainHit).IsContinue());
    CHECK_EQ(immune->GetAuraDuration(), int32(0));
    delete immune;

    // With the glyph the periodic damage is the bolt's, and its time stays.
    SpellAuraHolder* burning = HolderWithOneAura(spell, target, EFFECT_INDEX_2, 5);
    burning->SetAuraDuration(12000);
    AuraApplyContext glyphedApply(target, &glyphed, SpellRow(row, kFrostfireBolt), AuraHandle(*burning), true);
    CHECK(registry.Dispatch<AuraApplyHook>(kFrostfireBolt, glyphedApply).IsContinue());
    CHECK_EQ(burning->GetAuraDuration(), int32(12000));
    delete burning;
}

TEST(MageScripts_FrostfireBoltsFourthGlyphedBoltRewritesTheBurnWithItsOwnHitAtThreeStacks)
{
    SpellHandlerRegistry registry;
    RegisterMageScripts(registry);
    static StoredAuras glyphRows;
    static StoredPeriodic periodicRows;
    StoreAuras(glyphRows, kGlyphOfFrostfire, MAX_EFFECT_INDEX, kGlyphPercent);
    SpellEntry const* periodic = StorePeriodic(periodicRows, kPeriodicSpell);
    SpellRowStorage row;
    BareCreature target;
    BareCreature glyphed;
    HolderStorage glyph;
    glyphed.HoldAura(kGlyphOfFrostfire, EmptyHolder(glyph));

    // The caster's holder at three stacks with the third bolt's tick of 69 and the time that bolt left it.
    SpellAuraHolder* holder = HolderWithOneAura(periodic, target, EFFECT_INDEX_0, 1);
    holder->SetStackAmount(3);
    holder->SetAuraMaxDuration(12000);
    holder->SetAuraDuration(12000);
    target.HoldAura(kFrostfireBolt, *holder);
    AuraHandle(*holder).SetAmount(EFFECT_INDEX_0, 69);
    CHECK_EQ(holder->GetStackAmount(), uint32(3));

    // The fourth bolt's hit, 2000 (1900 dealt and 100 absorbed): the stacks stay at three and the tick is the newest
    // hit's share times three, 3 x (int(2000 x 3 / 100) / 4) = 45, below the 69 it replaces, not the 15 of one
    // stack; a hit of 4000 gives 3 x (120 / 4) = 90.
    AfterHitContext fourth(glyphed, target, SpellRow(row, kFrostfireBolt), 1900, false, 100, 0, false);
    CHECK(registry.Dispatch<AfterHitHook>(kFrostfireBolt, fourth).IsContinue());
    CHECK_EQ(holder->GetStackAmount(), uint32(3));
    CHECK_EQ(AuraHandle(*holder).Amount(EFFECT_INDEX_0), int32(45));
    AfterHitContext bigger(glyphed, target, SpellRow(row, kFrostfireBolt), 4000, false, 0, 0, false);
    CHECK(registry.Dispatch<AfterHitHook>(kFrostfireBolt, bigger).IsContinue());
    CHECK_EQ(holder->GetStackAmount(), uint32(3));
    CHECK_EQ(AuraHandle(*holder).Amount(EFFECT_INDEX_0), int32(90));
    delete holder;
}

TEST(MageScripts_FrostfireBoltsAfterHitHoldsAnUnglyphedBoltAtOneStack)
{
    SpellHandlerRegistry registry;
    RegisterMageScripts(registry);
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(registry.Find<AfterHitHook>(kFrostfireBolt) != NULL);
    CHECK(game.Find<AfterHitHook>(kFrostfireBolt) == registry.Find<AfterHitHook>(kFrostfireBolt));
    CHECK_EQ(registry.CountAt(AfterHitHook::Key), std::size_t(4));
    CHECK_EQ(game.CountAt(AfterHitHook::Key), SpellHandlerGolden::RowsWithClassScripts(registry, AfterHitHook::Key));

    // A heal, and a hit on a target that holds no Frostfire Bolt of the caster, change nothing.
    BareCreature caster;
    BareCreature target;
    SpellRowStorage row;
    AfterHitContext heal(caster, target, SpellRow(row, kFrostfireBolt), 3000, false, 0, 0, true);
    CHECK(registry.Dispatch<AfterHitHook>(kFrostfireBolt, heal).IsContinue());
    AfterHitContext nothingHeld(caster, target, SpellRow(row, kFrostfireBolt), 3000, false, 0, 0, false);
    CHECK(registry.Dispatch<AfterHitHook>(kFrostfireBolt, nothingHeld).IsContinue());
    CHECK(target.Auras().GetSpellAuraHolderMap().empty());

    // The caster's holder of the bolt on the target, its one aura a slow of -40, stacked to three by the engine: -120.
    // The bare creatures' guids are all empty, so the holder is the caster's.
    static StoredAuras rows;
    SpellEntry const* slow = StoreAuras(rows, kSlowAuraSpell, 1, -40);
    SpellAuraHolder* holder = AuraHolder(slow, target);
    holder->SetStackAmount(3);
    target.HoldAura(kFrostfireBolt, *holder);
    CHECK_EQ(AuraHandle(*holder).Amount(EFFECT_INDEX_0), int32(-120));

    // With Glyph of Frostfire on the caster the stacks stay; the glyph's row is not in the spell store here, and the
    // holder has no periodic damage, so no share is written either.
    BareCreature glyphed;
    HolderStorage glyph;
    glyphed.HoldAura(kGlyphOfFrostfire, EmptyHolder(glyph));
    AfterHitContext glyphedHit(glyphed, target, SpellRow(row, kFrostfireBolt), 3000, false, 0, 0, false);
    CHECK(registry.Dispatch<AfterHitHook>(kFrostfireBolt, glyphedHit).IsContinue());
    CHECK_EQ(holder->GetStackAmount(), uint32(3));
    CHECK_EQ(AuraHandle(*holder).Amount(EFFECT_INDEX_0), int32(-120));

    // Without the glyph the holder is set back to one stack, and the slow to its own -40.
    AfterHitContext plainHit(caster, target, SpellRow(row, kFrostfireBolt), 3000, false, 0, 0, false);
    CHECK(registry.Dispatch<AfterHitHook>(kFrostfireBolt, plainHit).IsContinue());
    CHECK_EQ(holder->GetStackAmount(), uint32(1));
    CHECK_EQ(AuraHandle(*holder).Amount(EFFECT_INDEX_0), int32(-40));

    // At one stack a second hit changes nothing.
    CHECK(registry.Dispatch<AfterHitHook>(kFrostfireBolt, plainHit).IsContinue());
    CHECK_EQ(holder->GetStackAmount(), uint32(1));
    CHECK_EQ(AuraHandle(*holder).Amount(EFFECT_INDEX_0), int32(-40));
    delete holder;
}
