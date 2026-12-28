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

/// Tests of the mage's Combustion, the script of spells/classes/mage/fire/Combustion.cpp:
/// its leaves and its rows at the hooks it registers them on, as the client's data holds the spells
/// they name.

#include "support/TestHarness.h"
#include "support/SpellHandlerGolden.h"
#include "spells/classes/mage/Mage.h"
#include "spells/classes/mage/fire/Combustion.h"
#include "game/spells/classes/mage/MageTestHelpers.h"
#include "spells/handlers/AurasHandlers.h"
#include "spells/data/SpellMgr.h"
#include "spells/hooks/DummyEffectHook.h"

using namespace MageTests;

namespace
{
    // A DoT's tick as the done damage of a DoT gives it: (base + coefficient x spell power) x Flashburn, truncated.
    int32 DoneTick(double base, double coefficient, double spellPower, double flashburn)
    {
        return int32((base + coefficient * spellPower) * flashburn);
    }

    // Combustion's tick as the engine gives it: the sum the script passes, then the new DoT's own Flashburn, truncated.
    int32 EngineTick(int32 sum, double flashburn)
    {
        return int32(double(sum) * flashburn);
    }

    // The class options and the Spell.dbc rows of the stacking test, kept alive for the rest of the run.
    const uint32 kOptionsCombustionDot = 94207;
    const uint32 kOptionsResistanceAura = 94208;
    const uint32 kOtherIconSpell = 94209;

    SpellClassOptionsEntry s_optionsCombustionDot;
    SpellClassOptionsEntry s_optionsResistanceAura;
    ServerSpell s_combustionDot;
    ServerSpell s_resistanceAura;
    ServerSpell s_otherIconSpell;

    // `spell` as one aura effect of `auraType` at its effect 0 with icon 33 and visual `visual`, put into the spell and
    // effect stores; `classOptionsId` 0 makes it a generic spell.
    void StoreIconSpell(ServerSpell& spell, uint32 spellId, uint32 classOptionsId, uint32 visual, uint32 auraType)
    {
        spell.Entry().ID = spellId;
        spell.Entry().ClassOptionsID = classOptionsId;
        spell.Entry().SpellIconID = 33;
        spell.Entry().SpellVisualID[0] = visual;
        spell.effect.SpellID = spellId;
        spell.effect.EffectIndex = EFFECT_INDEX_0;
        spell.effect.Effect = SPELL_EFFECT_APPLY_AURA;
        spell.effect.EffectAura = auraType;
        spell.effect.ImplicitTarget_0 = TARGET_CHAIN_DAMAGE;
        sSpellStore.SetEntry(spellId, &spell.Entry());
        AddSpellEffectEntry(&spell.effect);
    }

    // Combustion's DoT (83853: mage, class mask C 0x408, a periodic damage aura, icon 33, visual 19968), Resistance
    // Aura (19891: paladin, a resistance aura, icon 33, visual 321) and a generic resistance aura of icon 33, put into
    // the stores once.
    void StoreIcon33Spells()
    {
        static bool stored = false;
        if (stored)
        {
            return;
        }
        stored = true;
        s_optionsCombustionDot.SpellClassMask = ClassFamilyMask(0, 0x408);
        s_optionsCombustionDot.SpellClassSet = SPELLFAMILY_MAGE;
        s_optionsResistanceAura.SpellClassMask = ClassFamilyMask(0, 0);
        s_optionsResistanceAura.SpellClassSet = SPELLFAMILY_PALADIN;
        sSpellClassOptionsStore.SetEntry(kOptionsCombustionDot, &s_optionsCombustionDot);
        sSpellClassOptionsStore.SetEntry(kOptionsResistanceAura, &s_optionsResistanceAura);
        StoreIconSpell(s_combustionDot, 83853, kOptionsCombustionDot, 19968, SPELL_AURA_PERIODIC_DAMAGE);
        StoreIconSpell(s_resistanceAura, 19891, kOptionsResistanceAura, 321, SPELL_AURA_MOD_RESISTANCE);
        StoreIconSpell(s_otherIconSpell, kOtherIconSpell, 0, 0, SPELL_AURA_MOD_RESISTANCE);
    }
}

TEST(MageScripts_CombustionRunsOnTheDummyEffectHook)
{
    SpellHandlerRegistry registry;
    RegisterMageScripts(registry);
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    for (uint32 spellId : COMBUSTION_IDS)
    {
        CHECK(registry.Find<DummyEffectHook>(spellId) != NULL);
        CHECK(game.Find<DummyEffectHook>(spellId) == registry.Find<DummyEffectHook>(spellId));
    }
    CHECK_EQ(registry.CountAt(DummyEffectHook::Key),
             sizeof(COMBUSTION_IDS) / sizeof(uint32) + sizeof(IMPACT_SPREAD_IDS) / sizeof(uint32) +
                 sizeof(ORB_DUMMY_EFFECT_IDS) / sizeof(uint32) + sizeof(IMAGE_DUMMY_EFFECT_IDS) / sizeof(uint32) +
                 sizeof(RITUAL_OF_REFRESHMENT_IDS) / sizeof(uint32) + sizeof(CASTS_DUMMY_IDS) / sizeof(uint32));
    CHECK_EQ(game.CountAt(DummyEffectHook::Key),
             SpellHandlerGolden::RowsWithClassScripts(registry, DummyEffectHook::Key));

    // With no unit target the script casts nothing and ends the effect, so the mage family switch does not run; the
    // effect's value stays as it is.
    BareCreature caster;
    SpellRowStorage row;
    int32 value = 100;
    int32 word = 0;
    DummyEffectContext noTarget(caster, NULL, NULL, NULL, SpellRow(row, 11129), EFFECT_INDEX_0, value, ObjectGuid(), NULL,
                                word);
    CHECK(registry.Dispatch<DummyEffectHook>(11129, noTarget).IsReturn());
    CHECK_EQ(value, int32(100));

    // An effect other than the script effect, with a unit target, ends the effect too and casts nothing: the target
    // holds no aura afterwards.
    BareCreature target;
    DummyEffectContext otherEffect(caster, &target, NULL, NULL, SpellRow(row, 11129), EFFECT_INDEX_1, value, ObjectGuid(),
                                   &target, word);
    CHECK(registry.Dispatch<DummyEffectHook>(11129, otherEffect).IsReturn());
    CHECK(target.Auras().GetSpellAuraHolderMap().empty());
    CHECK_EQ(value, int32(100));
}

TEST(MageScripts_CombustionTickIsThePerSecondSumWithIgnitesShareBeforeMastery)
{
    // Ignite 2000 every 2 s, Pyroblast 500 and Living Bomb 700 every 3 s: 1000 + 166.67 + 233.33 = 1400 a second.
    Mage::DotShare const pyroblastAndBomb[] = { { 500, 3000 }, { 700, 3000 } };
    Mage::DotShare const ignite = { 2000, 2000 };
    CHECK_EQ(Mage::CombustionTick(pyroblastAndBomb, 2, &ignite), int32(1400));

    // Ignite's share is its tick before mastery and is not divided by a held mastery: an Ignite that hit at 1.224
    // still gives 1400, not 1000 / 1.224 + 400, so the engine's Flashburn on 83853 reaches it once, at the cast.
    Mage::DotShare igniteHitAtMastery = { 2000, 2000 };
    igniteHitAtMastery.heldMastery = 1.224f;
    CHECK_EQ(Mage::CombustionTick(pyroblastAndBomb, 2, &igniteHitAtMastery), int32(1400));

    // A hasted Pyroblast ticks every 2400 ms, so it gives more a second: 1000 + 208.33 + 233.33 = 1441.67, truncated
    // once after the sum.
    Mage::DotShare const hasted[] = { { 500, 2400 }, { 700, 3000 } };
    CHECK_EQ(Mage::CombustionTick(hasted, 2, &ignite), int32(1441));

    // Nothing to combine gives a tick of 0; Ignite alone gives its share a second.
    CHECK_EQ(Mage::CombustionTick(NULL, 0, NULL), int32(0));
    Mage::DotShare const igniteAlone = { 1300, 2000 };
    CHECK_EQ(Mage::CombustionTick(NULL, 0, &igniteAlone), int32(650));

    // A share with no period adds nothing, and a sum below 0 is 0.
    Mage::DotShare const noPeriod[] = { { 500, 0 }, { 700, 3000 } };
    CHECK_EQ(Mage::CombustionTick(noPeriod, 2, NULL), int32(233));
    Mage::DotShare const negative[] = { { -900, 3000 } };
    CHECK_EQ(Mage::CombustionTick(negative, 1, NULL), int32(0));
}

TEST(MageScripts_CombustionTickGivesBackWhatResilienceTookFromIgnitesHit)
{
    // The target's resilience leaves 0.625 of a hit: Ignite's 1000 a second goes in as 1600, which the tick of 83853
    // brings back to 1000. Pyroblast's share is not divided: its hit is 83853's tick.
    Mage::DotShare const pyroblast[] = { { 600, 3000 } };
    Mage::DotShare ignite = { 2000, 2000 };
    ignite.resilienceKept = 0.625f;
    CHECK_EQ(Mage::CombustionTick(pyroblast, 1, &ignite), int32(1800));
}

TEST(MageScripts_CombustionTickRaisesEachShareByItsLowHealthBonusButNotIgnites)
{
    // Pyroblast 487 and Living Bomb 700 every 3 s at Molten Fury's 1.12: 162.33 x 1.12 + 233.33 x 1.12 = 443.1.
    Mage::DotShare const ignite = { 2000, 2000, 1.12f };
    Mage::DotShare const raised[] = { { 487, 3000, 1.12f }, { 700, 3000, 1.12f } };
    CHECK_EQ(Mage::CombustionTick(raised, 2, NULL), int32(443));

    // Ignite's share, 1000 a second, takes none of it: the sum is 1443.1.
    CHECK_EQ(Mage::CombustionTick(raised, 2, &ignite), int32(1443));

    // A share left at the default, or given 0 or below, counts as it is: 162.33 + 233.33.
    Mage::DotShare const plain[] = { { 487, 3000 }, { 700, 3000, 0.0f } };
    CHECK_EQ(Mage::CombustionTick(plain, 2, NULL), int32(395));
    Mage::DotShare const below[] = { { 487, 3000, -1.0f } };
    CHECK_EQ(Mage::CombustionTick(below, 1, NULL), int32(162));

    // Each share has its own bonus: one raised, one not.
    Mage::DotShare const mixed[] = { { 600, 3000, 1.12f }, { 600, 3000 } };
    CHECK_EQ(Mage::CombustionTick(mixed, 2, NULL), int32(424));
}

TEST(MageScripts_CombustionTickBuildsLivingBombAndPyroblastFromSpellPowerAndMasteryWithFlashburnOnce)
{
    // Living Bomb (500 + 0.3 x spell power) and Pyroblast (280 + 0.11 x spell power) rebuilt at the cast over their
    // unhasted 3 s period, each tick holding the cast's Flashburn and divided by it, so that the engine's Flashburn on
    // 83853 gives it back once. Ignite's tick before its mastery is 2000 every 2 s.
    double const spellPowers[] = { 3000.0, 5200.0 };
    double const masteries[] = { 1.0, 1.224, 1.31 };
    for (double spellPower : spellPowers)
    {
        for (double flashburn : masteries)
        {
            int32 const bomb = DoneTick(500.0, 0.3, spellPower, flashburn);
            int32 const pyroblast = DoneTick(280.0, 0.11, spellPower, flashburn);
            Mage::DotShare shares[] = { { pyroblast, 3000 }, { bomb, 3000 } };
            shares[0].heldMastery = float(flashburn);
            shares[1].heldMastery = float(flashburn);
            Mage::DotShare const ignite = { 2000, 2000 };
            int32 const tick = EngineTick(Mage::CombustionTick(shares, 2, &ignite), flashburn);

            // Ignite/2 x M + LB(SP, M)/3 + Pyroblast(SP, M)/3: Flashburn once in each term.
            double const expected = 1000.0 * flashburn + double(bomb) / 3.0 + double(pyroblast) / 3.0;
            CHECK(double(tick) >= expected - 2.0 && double(tick) <= expected + 0.001);
        }
    }

    // More spell power moves the shares: +1200 raises the sum by (0.3 + 0.11) x 1200 / 3 = 164 before the engine's
    // Flashburn.
    Mage::DotShare low[] = { { DoneTick(280.0, 0.11, 3000.0, 1.224), 3000 }, { DoneTick(500.0, 0.3, 3000.0, 1.224), 3000 } };
    Mage::DotShare high[] = { { DoneTick(280.0, 0.11, 4200.0, 1.224), 3000 }, { DoneTick(500.0, 0.3, 4200.0, 1.224), 3000 } };
    for (Mage::DotShare& share : low)
    {
        share.heldMastery = 1.224f;
    }
    for (Mage::DotShare& share : high)
    {
        share.heldMastery = 1.224f;
    }
    int32 const gain = Mage::CombustionTick(high, 2, NULL) - Mage::CombustionTick(low, 2, NULL);
    CHECK(gain >= 163 && gain <= 165);

    // A share holding Flashburn that is not divided would carry it twice once the engine's own is on it.
    Mage::DotShare undivided[] = { { 1224, 3000 } };
    Mage::DotShare divided[] = { { 1224, 3000 } };
    divided[0].heldMastery = 1.224f;
    CHECK_EQ(Mage::CombustionTick(undivided, 1, NULL), int32(408));
    CHECK_EQ(Mage::CombustionTick(divided, 1, NULL), int32(333));

    // A held mastery of 0 or below leaves the share as it is.
    divided[0].heldMastery = 0.0f;
    CHECK_EQ(Mage::CombustionTick(divided, 1, NULL), int32(408));
    divided[0].heldMastery = -1.0f;
    CHECK_EQ(Mage::CombustionTick(divided, 1, NULL), int32(408));
}

TEST(MageScripts_CombustionTickGivesBackWhatResilienceTookFromFrostfireBoltsHit)
{
    // 900 over 3 s is 300 a second; the hit behind it kept 0.625 of itself: 480.
    Mage::DotShare glyphed[] = { { 900, 3000 } };
    glyphed[0].resilienceKept = 0.625f;
    CHECK_EQ(Mage::CombustionTick(glyphed, 1, NULL), int32(480));
}

TEST(MageScripts_CombustionTickOverTheUnhastedPeriodNotTheHastedOne)
{
    // Each share is over the spell's own 3000 ms, whatever period a hasted aura ticks at: 900 and 1500 over 3 s.
    Mage::DotShare const unhasted[] = { { 900, 3000 }, { 1500, 3000 } };
    CHECK_EQ(Mage::CombustionTick(unhasted, 2, NULL), int32(800));

    // The hasted period the aura holds, taken as the period, would put the shares 20% high: 2400 over 2.5 s.
    Mage::DotShare const hastedPeriod[] = { { 900, 2500 }, { 1500, 2500 } };
    CHECK_EQ(Mage::CombustionTick(hastedPeriod, 2, NULL), int32(960));
}

TEST(MageScripts_CombustionsDoTStacksWithTheOtherAurasOfItsIcon)
{
    // Two auras of one icon with no spell modifier effect do not stack (the generic same-icon rule), so a new holder
    // of one removes the other's from its unit. Combustion's DoT is exempt, both ways: it neither removes Resistance
    // Aura (or any other aura of icon 33) from its target nor is removed by it.
    StoreIcon33Spells();
    CHECK(sSpellStore.LookupEntry(83853) != NULL);
    CHECK(!sSpellMgr.IsNoStackSpellDueToSpell(83853, 19891));
    CHECK(!sSpellMgr.IsNoStackSpellDueToSpell(19891, 83853));
    CHECK(!sSpellMgr.IsNoStackSpellDueToSpell(83853, kOtherIconSpell));
    CHECK(!sSpellMgr.IsNoStackSpellDueToSpell(kOtherIconSpell, 83853));

    // The rule itself stands for the other auras of the icon.
    CHECK(sSpellMgr.IsNoStackSpellDueToSpell(19891, kOtherIconSpell));
    CHECK(sSpellMgr.IsNoStackSpellDueToSpell(kOtherIconSpell, 19891));
}
