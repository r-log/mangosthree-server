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

/// Tests of the mage's Fingers Of Frost, the script of spells/classes/mage/frost/FingersOfFrost.cpp:
/// its leaves and its rows at the hooks it registers them on, as the client's data holds the spells
/// they name.

#include "support/TestHarness.h"
#include "support/SpellHandlerGolden.h"
#include "spells/classes/mage/Mage.h"
#include "spells/classes/mage/frost/FingersOfFrost.h"
#include "spells/classes/mage/frost/FrostShared.h"
#include "game/spells/classes/mage/MageTestHelpers.h"
#include "spells/data/SpellMgr.h"
#include "spells/hooks/AfterCastHook.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/DamageDoneHook.h"
#include "spells/hooks/LaunchHook.h"

using namespace MageTests;

namespace
{
    // The class options and the Spell.dbc rows of the Fingers of Frost stacking test: mage spells of icon 2947, a
    // passive one as the talent's ranks (44543, 44545, 83074) are and one that is not, as the buff (44544) is; the
    // test rows carry no effects. The test takes the rows out of the spell store again.
    const uint32 kOptionsFingersOfFrost = 94270;
    const uint32 kFingersTalentRow = 94271;
    const uint32 kFingersBuffRow = 94272;

    SpellClassOptionsEntry s_optionsFingersOfFrost;
    ServerSpell s_fingersTalentRow;
    ServerSpell s_fingersBuffRow;

    void StoreIcon2947Spell(ServerSpell& spell, uint32 spellId, uint32 attributes)
    {
        spell.Entry().ID = spellId;
        spell.Entry().ClassOptionsID = kOptionsFingersOfFrost;
        spell.Entry().SpellIconID = 2947;
        spell.Entry().Attributes = attributes;
        sSpellStore.SetEntry(spellId, &spell.Entry());
    }
}

TEST(MageScripts_FingersOfFrostsTalentAndItsBuffStandTogether)
{
    // The mage spells of icon 2947 that are auras: the talent's three ranks, passive, of which a mage holds one, and
    // the buff, not passive. A passive aura and one that is not stand together before any rule of their icon.
    s_optionsFingersOfFrost.SpellClassMask = ClassFamilyMask(0, 0);
    s_optionsFingersOfFrost.SpellClassSet = SPELLFAMILY_MAGE;
    sSpellClassOptionsStore.SetEntry(kOptionsFingersOfFrost, &s_optionsFingersOfFrost);
    StoreIcon2947Spell(s_fingersTalentRow, kFingersTalentRow, SPELL_ATTR_PASSIVE);
    StoreIcon2947Spell(s_fingersBuffRow, kFingersBuffRow, 0);
    CHECK(!sSpellMgr.IsNoStackSpellDueToSpell(kFingersTalentRow, kFingersBuffRow));
    CHECK(!sSpellMgr.IsNoStackSpellDueToSpell(kFingersBuffRow, kFingersTalentRow));

    sSpellStore.SetEntry(kFingersTalentRow, NULL);
    sSpellStore.SetEntry(kFingersBuffRow, NULL);
    CHECK(sSpellStore.LookupEntry(kFingersBuffRow) == NULL);
}

TEST(MageScripts_FingersOfFrostRefusesFrostArmorsChillAndTheFirstRankOrbButNotAGlyphedFrostfireBolt)
{
    CHECK(Mage::RefusesChillSource(7321));
    CHECK(Mage::RefusesChillSource(95969));
    for (uint32 spellId : { 116u, 120u, 12484u, 12485u, 84721u, 44614u, 83154u })
    {
        CHECK(!Mage::RefusesChillSource(spellId));
    }

    // The check-proc hook of the three ranks, at a hit, the event their row takes: Frost Armor's Chilled and the
    // first-rank orb hit are dropped; a Frostbolt and a Frostfire Bolt go on, the bolt with Glyph of Frostfire on the
    // owner too.
    SpellHandlerRegistry registry;
    RegisterMageScripts(registry);
    BareCreature owner;
    BareCreature glyphed;
    HolderStorage holder;
    HolderStorage glyph;
    glyphed.HoldAura(kGlyphOfFrostfire, EmptyHolder(glyph));
    SpellRowStorage talentRow;
    SpellRowStorage eventRow;
    for (uint32 talent : FINGERS_OF_FROST_IDS)
    {
        struct Vector
        {
            Unit const* owner;
            uint32 procSpell;
            bool refused;
        };
        Vector const vectors[] =
        {
            { &owner, 7321, true }, { &owner, 95969, true }, { &owner, 116, false }, { &owner, 12484, false },
            { &owner, 44614, false }, { &glyphed, 44614, false }, { &glyphed, 116, false },
        };
        for (Vector const& v : vectors)
        {
            CheckProcContext ctx(*v.owner, NULL, SpellRow(talentRow, talent), AuraHandle(EmptyHolder(holder)),
                                 &SpellRow(eventRow, v.procSpell), 0x10000, PROC_EX_NORMAL_HIT, 0);
            SpellHandlerOutcome<bool> outcome = registry.Dispatch<CheckProcHook>(talent, ctx);
            CHECK_EQ(outcome.IsReturn() && !outcome.GetValue(), v.refused);
            CHECK_EQ(outcome.IsContinue(), !v.refused);
        }
    }
}

TEST(MageScripts_IceLanceDoublesAtAFrozenTargetAndTakesAQuarterMoreWithAFingersCharge)
{
    CHECK(Near(Mage::IceLanceMultiplier(false, false, 100, 25), 1.0f));
    CHECK(Near(Mage::IceLanceMultiplier(true, false, 100, 25), 2.0f));
    CHECK(Near(Mage::IceLanceMultiplier(true, true, 100, 25), 2.5f));
    CHECK(Near(Mage::IceLanceMultiplier(true, true, 0, 25), 1.25f));
}

TEST(MageScripts_ASpellUsesAFingersChargeByTheBuffNotByTheTargetsState)
{
    BareCreature none;
    BareCreature fingers;
    BareCreature both;
    HolderStorage fingersStorage;
    HolderStorage bothFingers;
    HolderStorage bothBrainFreeze;
    fingers.HoldAura(kFingersOfFrost, EmptyHolder(fingersStorage));
    both.HoldAura(kFingersOfFrost, EmptyHolder(bothFingers));
    both.HoldAura(kBrainFreezeBuff, EmptyHolder(bothBrainFreeze));
    SpellRowStorage row;
    for (uint32 spellId : { kIceLance, kDeepFreeze })
    {
        CHECK(Mage::UsesFingers(fingers, SpellRow(row, spellId), 0));
        CHECK(Mage::UsesFingers(fingers, SpellRow(row, spellId), 1500));
        CHECK(Mage::UsesFingers(both, SpellRow(row, spellId), 0));
        CHECK(!Mage::UsesFingers(none, SpellRow(row, spellId), 0));
    }
    // A Frostfire Bolt uses one only when Brain Freeze's buff made it instant: not one cast in full, under a buff that
    // came during its cast either.
    CHECK(!Mage::UsesFingers(fingers, SpellRow(row, kFrostfireBoltSpell), 0));
    CHECK(Mage::UsesFingers(both, SpellRow(row, kFrostfireBoltSpell), 0));
    CHECK(!Mage::UsesFingers(both, SpellRow(row, kFrostfireBoltSpell), 2500));
    CHECK(!Mage::UsesFingers(both, SpellRow(row, kFrostfireBoltSpell), 1));
    for (uint32 spellId : { kFrostbolt, kDeepFreezeDamage, 133u, 120u })
    {
        CHECK(!Mage::UsesFingers(both, SpellRow(row, spellId), 0));
    }
}

TEST(MageScripts_FingersOfFrostsUsersTakeTheChargeAtTheLaunchHookAndNowhereElse)
{
    // Ice Lance, Deep Freeze, Frostfire Bolt and Fireball share one body at the launch hook, in the game's table too,
    // and hold no after-cast row; of the other Frost spells only Ice Block and Icy Veins hold a launch row, each with a body of its own,
    // and Blizzard holds Arcane Potency's channel row with Arcane Missiles.
    SpellHandlerRegistry registry;
    RegisterMageScripts(registry);
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    SpellHandler<LaunchHook>::Function const body = registry.Find<LaunchHook>(kIceLance);
    CHECK(body != NULL);
    for (uint32 spellId : FROST_LAUNCH_IDS)
    {
        CHECK(registry.Find<LaunchHook>(spellId) == body);
        CHECK(game.Find<LaunchHook>(spellId) == body);
        CHECK(game.Find<AfterCastHook>(spellId) == NULL);
    }
    for (uint32 spellId : ICE_BLOCK_LAUNCH_IDS)
    {
        CHECK(game.Find<LaunchHook>(spellId) != NULL);
        CHECK(game.Find<LaunchHook>(spellId) != body);
    }
    for (uint32 spellId : ICY_VEINS_LAUNCH_IDS)
    {
        CHECK(game.Find<LaunchHook>(spellId) != NULL);
        CHECK(game.Find<LaunchHook>(spellId) != body);
    }
    for (uint32 spellId : ARCANE_POTENCY_CHANNEL_IDS)
    {
        CHECK(game.Find<LaunchHook>(spellId) != NULL);
        CHECK(game.Find<LaunchHook>(spellId) != body);
    }
    CHECK_EQ(registry.CountAt(LaunchHook::Key),
             sizeof(FROST_LAUNCH_IDS) / sizeof(uint32) + sizeof(ICE_BLOCK_LAUNCH_IDS) / sizeof(uint32) +
             sizeof(ICY_VEINS_LAUNCH_IDS) / sizeof(uint32) + sizeof(ARCANE_POTENCY_CHANNEL_IDS) / sizeof(uint32));
    CHECK_EQ(game.CountAt(LaunchHook::Key), SpellHandlerGolden::RowsWithClassScripts(registry, LaunchHook::Key));
    for (uint32 spellId : { kFrostbolt, kDeepFreezeDamage, 120u, 122u, 11113u })
    {
        CHECK(game.Find<LaunchHook>(spellId) == NULL);
    }

    // The damage-done hook, which reckons a travelling spell's hit at its launch, leaves Fingers of Frost's holder as
    // it is: the charge is taken at the launch hook alone.
    BareCreature victim;
    SpellRowStorage row;
    BareCreature fingersMage;
    HolderStorage fingersStorage;
    SpellAuraHolder& fingersHolder = EmptyHolder(fingersStorage);
    fingersMage.HoldAura(kFingersOfFrost, fingersHolder);
    for (uint32 spellId : { kIceLance, kFrostfireBoltSpell, kFrostbolt })
    {
        float mod = 1.0f;
        DamageDoneContext ctx(fingersMage, victim, SpellRow(row, spellId), SPELL_DIRECT_DAMAGE, mod);
        CHECK(registry.Dispatch<DamageDoneHook>(spellId, ctx).IsContinue());
    }
    CHECK_EQ(AuraHandle(fingersHolder).ScriptWord(EFFECT_INDEX_0), int32(0));

    // At the launch hook a caster without either buff is passed by, and so is a Frostfire Bolt cast with Fingers of
    // Frost but without Brain Freeze's buff: neither uses a charge.
    BareCreature none;
    for (uint32 spellId : FROST_LAUNCH_IDS)
    {
        LaunchContext launch(none, SpellRow(row, spellId), 0);
        CHECK(registry.Dispatch<LaunchHook>(spellId, launch).IsContinue());
    }
    CHECK(!Mage::UseFingersCharge(none));
    LaunchContext hardCast(fingersMage, SpellRow(row, kFrostfireBoltSpell), 2750);
    CHECK(registry.Dispatch<LaunchHook>(kFrostfireBoltSpell, hardCast).IsContinue());
    CHECK(fingersMage.Auras().HasAura(kFingersOfFrost));

    // A Fireball and a Frostfire Bolt that took their cast time keep Brain Freeze's buff, which came during the cast.
    BareCreature brainFreezeMage;
    HolderStorage brainFreezeStorage;
    brainFreezeMage.HoldAura(kBrainFreezeBuff, EmptyHolder(brainFreezeStorage));
    for (uint32 spellId : { 133u, kFrostfireBoltSpell })
    {
        LaunchContext tookItsTime(brainFreezeMage, SpellRow(row, spellId), 2500);
        CHECK(registry.Dispatch<LaunchHook>(spellId, tookItsTime).IsContinue());
        CHECK(brainFreezeMage.Auras().HasAura(kBrainFreezeBuff));
    }

    // A Frostfire Bolt cast in full under both buffs keeps both: the buff did not make it instant, so it uses no
    // charge either.
    BareCreature bothMage;
    HolderStorage bothFingers;
    HolderStorage bothBrainFreeze;
    bothMage.HoldAura(kFingersOfFrost, EmptyHolder(bothFingers));
    bothMage.HoldAura(kBrainFreezeBuff, EmptyHolder(bothBrainFreeze));
    LaunchContext fullBolt(bothMage, SpellRow(row, kFrostfireBoltSpell), 2500);
    CHECK(registry.Dispatch<LaunchHook>(kFrostfireBoltSpell, fullBolt).IsContinue());
    CHECK(bothMage.Auras().HasAura(kFingersOfFrost));
    CHECK(bothMage.Auras().HasAura(kBrainFreezeBuff));
}
