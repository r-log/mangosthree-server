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

/// Tests of spells/classes/paladin/retribution/AncientKings.cpp: the five rows it registers (the form's apply and
/// pre-hit rows, the check-proc row of Ancient Crusader and the on-proc rows of its two auras), in the game's table and
/// the golden too; the proc gates (an event that dealt damage gives a stack; an event of no damage, a hit an absorb
/// took whole and Consecration's tick give none); the check-proc row's answer for each; the on-proc rows' answers; the
/// apply row's answer at both calls and the pre-hit row's change of the hit's effect mask (it takes the form's second
/// effect, the spell the client's data lacks, off the hit and nothing else). The unit tests' spell store holds none of
/// the spells, so a cast lands nothing here; scenarios 2080 and 2081 read the guardian and the stacks.

#include "TestHarness.h"
#include "SpellHandlerGolden.h"
#include "spells/classes/paladin/retribution/AncientKings.h"
#include "spells/classes/paladin/protection/GuardianOfAncientKings.h"
#include "spells/SpellCooldownMgr.h"
#include "spells/data/SpellMgr.h"
#include "spells/paladin/PaladinTestHelpers.h"

#include <cstddef>
#include <utility>

using namespace PaladinTests;

namespace
{
    // The Retribution form, Ancient Crusader of the paladin and of the guardian, Ancient Power and Consecration's tick
    // (Spell.dbc); two attacks the stacks follow (Crusader Strike, Holy Wrath) and the other two forms.
    uint32 const kForm = 86698;
    uint32 const kPaladinAura = 86701;
    uint32 const kGuardianAura = 86703;
    uint32 const kAncientPower = 86700;
    uint32 const kTick = 81297;
    uint32 const kCrusaderStrike = 35395;
    uint32 const kHolyWrath = 2812;

    // The check-proc row's answer for an event of `procSpellId` (0: a white swing, which has no spell) of the paladin:
    // 1 for Return(true), 0 for Return(false), -1 for Continue.
    int CheckProcAnswer(SpellHandlerRegistry& registry, BareCreature& owner, BareCreature& victim, uint32 procSpellId)
    {
        SpellRowStorage auraStorage;
        SpellRowStorage procStorage;
        SpellEntry const& aura = SpellRow(auraStorage, kPaladinAura);
        SpellEntry const* procSpell = procSpellId ? &SpellRow(procStorage, procSpellId) : NULL;
        HolderStorage holderStorage;
        uint32 const flag = procSpell ? uint32(PROC_FLAG_SUCCESSFUL_NEGATIVE_SPELL_HIT)
                                      : uint32(PROC_FLAG_SUCCESSFUL_MELEE_HIT);
        CheckProcContext ctx(owner, &victim, aura, AuraHandle(EmptyHolder(holderStorage)), procSpell, flag,
                             PROC_EX_NORMAL_HIT, 1000);
        SpellHandlerOutcome<bool> outcome = registry.Dispatch<CheckProcHook>(kPaladinAura, ctx);
        if (outcome.IsContinue())
        {
            return -1;
        }
        return outcome.IsReturn() && outcome.GetValue() ? 1 : 0;
    }

    // The on-proc row's answer of the aura `auraId` for an event of `damage` and `absorbed` at the aura's effect `eff`
    // of `owner`: 1 when it casts a stack (Return with SPELL_AURA_PROC_OK; the unit tests' spell store lacks 86700, so
    // the cast lands nothing), 0 when it drops the event (Return with SPELL_AURA_PROC_CANT_TRIGGER), -1 for any other
    // outcome.
    int ProcAnswer(SpellHandlerRegistry& registry, uint32 auraId, BareCreature& owner, BareCreature& victim,
                   SpellEffectIndex eff, uint32 damage, uint32 absorbed)
    {
        SpellRowStorage auraStorage;
        SpellRowStorage procStorage;
        SpellEntry const& aura = SpellRow(auraStorage, auraId);
        SpellEntry const& procSpell = SpellRow(procStorage, kCrusaderStrike);
        HolderStorage holderStorage;
        SpellCooldownMgr cooldowns;
        OnProcContext ctx(owner, &victim, aura, eff, AuraHandle(EmptyHolder(holderStorage)), &procSpell,
                          PROC_FLAG_SUCCESSFUL_MELEE_SPELL_HIT, PROC_EX_NORMAL_HIT, damage, 50, ObjectGuid(), 0, NULL,
                          cooldowns, NULL, absorbed);
        SpellHandlerOutcome<SpellAuraProcResult> outcome = registry.Dispatch<OnProcHook>(auraId, ctx);
        if (!outcome.IsReturn())
        {
            return -1;
        }
        SpellAuraProcResult const answer = outcome.GetValue();
        return answer == SPELL_AURA_PROC_CANT_TRIGGER ? 0 : answer == SPELL_AURA_PROC_OK ? 1 : -1;
    }
}

TEST(PaladinAncientKings_TheFileHoldsItsFiveRowsInTheGameAndTheGolden)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Paladin::RegisterAncientKings(registry), uint32(5));
    CHECK_EQ(registry.Count(), std::size_t(5));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(AuraApplyHook::Key), std::size_t(1));
    CHECK_EQ(registry.CountAt(PreHitHook::Key), std::size_t(1));
    CHECK_EQ(registry.CountAt(CheckProcHook::Key), std::size_t(1));
    CHECK_EQ(registry.CountAt(OnProcHook::Key), std::size_t(2));
    CHECK(registry.Find<AuraApplyHook>(kForm) != NULL);
    CHECK(registry.Find<PreHitHook>(kForm) != NULL);
    CHECK(registry.Find<CheckProcHook>(kPaladinAura) != NULL);
    CHECK(registry.Find<OnProcHook>(kPaladinAura) != NULL);
    CHECK(registry.Find<OnProcHook>(kGuardianAura) != NULL);

    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(game.Find<AuraApplyHook>(kForm) == registry.Find<AuraApplyHook>(kForm));
    CHECK(game.Find<PreHitHook>(kForm) == registry.Find<PreHitHook>(kForm));
    CHECK(game.Find<CheckProcHook>(kPaladinAura) == registry.Find<CheckProcHook>(kPaladinAura));
    CHECK(game.Find<OnProcHook>(kPaladinAura) == registry.Find<OnProcHook>(kPaladinAura));
    CHECK(game.Find<OnProcHook>(kGuardianAura) == registry.Find<OnProcHook>(kGuardianAura));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AuraApplyHook::Key), kForm)));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(PreHitHook::Key), kForm)));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(CheckProcHook::Key), kPaladinAura)));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(OnProcHook::Key), kPaladinAura)));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(OnProcHook::Key), kGuardianAura)));

    // The guardian's aura has no check-proc row (nothing but its guardian's swings reaches it), Ancient Power holds no
    // row at all (it is cast by the two on-proc rows), and the other two forms hold none of the form's kinds.
    CHECK(game.Find<CheckProcHook>(kGuardianAura) == NULL);
    CHECK(!SpellHandlerGolden::Holds(std::make_pair(uint32(CheckProcHook::Key), kGuardianAura)));
    for (uint32 spellId : { kAncientPower, Paladin::GUARDIAN_HOLY, Paladin::GUARDIAN_PROTECTION })
    {
        CHECK(game.Find<AuraApplyHook>(spellId) == NULL);
        CHECK(game.Find<PreHitHook>(spellId) == NULL);
        CHECK(game.Find<CheckProcHook>(spellId) == NULL);
        CHECK(game.Find<OnProcHook>(spellId) == NULL);
        CHECK(!SpellHandlerGolden::Holds(std::make_pair(uint32(AuraApplyHook::Key), spellId)));
        CHECK(!SpellHandlerGolden::Holds(std::make_pair(uint32(PreHitHook::Key), spellId)));
        CHECK(!SpellHandlerGolden::Holds(std::make_pair(uint32(OnProcHook::Key), spellId)));
    }

    // The form is the one the dispatch of Guardian of Ancient Kings casts for a Retribution paladin.
    CHECK_EQ(Paladin::GUARDIAN_RETRIBUTION, kForm);
}

TEST(PaladinAncientKings_AnEventThatDealtDamageGivesAStackAndAnEventOfNoneGivesNone)
{
    // A hit that dealt damage gives a stack, whatever an absorb took of it.
    CHECK(Paladin::AncientPowerFollows(1));
    CHECK(Paladin::AncientPowerFollows(5500));
    CHECK(Paladin::AncientPowerFollows(0xFFFFFFFFu));

    // A cast end, Judgement's own cast, a hit an absorb took whole (its damage is 0 after the absorb, the retail 4.3.4
    // sniff: no stack) and a miss that reached the hook with no damage: none.
    CHECK(!Paladin::AncientPowerFollows(0));

    // Every spell and a white swing may give a stack but Consecration's tick.
    CHECK(!Paladin::AncientPowerCountsSpell(kTick));
    for (uint32 spellId : { 0u, kCrusaderStrike, kHolyWrath, 20271u, 31804u, 85256u, 42463u, 20424u, 96172u, 26573u })
    {
        CHECK(Paladin::AncientPowerCountsSpell(spellId));
    }
}

TEST(PaladinAncientKings_TheCheckProcRowDropsConsecrationsTickAndLetsEveryOtherEventGoOn)
{
    SpellHandlerRegistry registry;
    Paladin::RegisterAncientKings(registry);
    BareCreature paladin;
    paladin.Be(50249, 2);
    BareCreature camel;
    camel.Be(50249, 3);

    // The tick is dropped; a white swing (no spell), Crusader Strike, Holy Wrath, a seal's extra hit and the others go
    // on to the engine's proc handling, which accepts the aura's own proc flags (Continue, never Return(true)).
    CHECK_EQ(CheckProcAnswer(registry, paladin, camel, kTick), 0);
    CHECK_EQ(CheckProcAnswer(registry, paladin, camel, 0), -1);
    CHECK_EQ(CheckProcAnswer(registry, paladin, camel, kCrusaderStrike), -1);
    CHECK_EQ(CheckProcAnswer(registry, paladin, camel, kHolyWrath), -1);
    CHECK_EQ(CheckProcAnswer(registry, paladin, camel, 42463), -1);
    CHECK_EQ(CheckProcAnswer(registry, paladin, camel, 26573), -1);
}

TEST(PaladinAncientKings_TheOnProcRowOfThePaladinCastsAStackForAnEventThatDealtDamageAtEffectZeroOnly)
{
    SpellHandlerRegistry registry;
    Paladin::RegisterAncientKings(registry);
    BareCreature paladin;
    paladin.Be(50249, 4);
    BareCreature camel;
    camel.Be(50249, 5);

    // A hit of damage casts the stack (the store lacks 86700: nothing lands), a part of it taken by an absorb or not.
    CHECK_EQ(ProcAnswer(registry, kPaladinAura, paladin, camel, EFFECT_INDEX_0, 3000, 0), 1);
    CHECK_EQ(ProcAnswer(registry, kPaladinAura, paladin, camel, EFFECT_INDEX_0, 1, 3000), 1);
    CHECK_EQ(ProcAnswer(registry, kPaladinAura, paladin, camel, EFFECT_INDEX_0, 1, 0), 1);
    CHECK(paladin.GetSpellAuraHolderMap().empty());

    // An event of no damage gives none, a hit an absorb took whole among them (the retail 4.3.4 sniff), and neither
    // does any effect but the aura's first.
    CHECK_EQ(ProcAnswer(registry, kPaladinAura, paladin, camel, EFFECT_INDEX_0, 0, 0), 0);
    CHECK_EQ(ProcAnswer(registry, kPaladinAura, paladin, camel, EFFECT_INDEX_0, 0, 3000), 0);
    CHECK_EQ(ProcAnswer(registry, kPaladinAura, paladin, camel, EFFECT_INDEX_1, 3000, 0), 0);
    CHECK_EQ(ProcAnswer(registry, kPaladinAura, paladin, camel, EFFECT_INDEX_2, 3000, 0), 0);
}

TEST(PaladinAncientKings_TheOnProcRowOfTheGuardianGivesNothingWhenTheGuardianHasNoOwner)
{
    SpellHandlerRegistry registry;
    Paladin::RegisterAncientKings(registry);
    BareCreature guardian;
    guardian.Be(46506, 6);
    BareCreature camel;
    camel.Be(50249, 7);

    // A guardian that no owner is found for (a map-less stand-in has none) gives no stack for any swing: the row reads
    // the owner before the event. The stack the owner gets for a swing of the guardian that has one is scenario
    // 2081's.
    CHECK(guardian.GetOwner() == NULL);
    CHECK_EQ(ProcAnswer(registry, kGuardianAura, guardian, camel, EFFECT_INDEX_0, 6000, 0), 0);
    CHECK_EQ(ProcAnswer(registry, kGuardianAura, guardian, camel, EFFECT_INDEX_0, 0, 6000), 0);
    CHECK_EQ(ProcAnswer(registry, kGuardianAura, guardian, camel, EFFECT_INDEX_0, 0, 0), 0);
    CHECK_EQ(ProcAnswer(registry, kGuardianAura, guardian, camel, EFFECT_INDEX_1, 6000, 0), 0);
}

TEST(PaladinAncientKings_TheApplyRowAnswersContinueAtBothCallsAndTheFormsPreHitRowTakesItsSecondEffectOffTheHit)
{
    SpellHandlerRegistry registry;
    Paladin::RegisterAncientKings(registry);
    BareCreature paladin;
    paladin.Be(50249, 8);
    SpellRowStorage row;
    HolderStorage storage;
    SpellAuraHolder& holder = EmptyHolder(storage);

    // The call before the stacking checks casts nothing; the call after it casts Ancient Crusader at the paladin and
    // looks for his guardian (the stand-in has none), and the unit tests' spell store lacks the aura, so no holder
    // lands. Both answer Continue: the holder's boosts go on as they were.
    for (bool real : { false, true })
    {
        AuraApplyContext ctx(paladin, &paladin, SpellRow(row, kForm), AuraHandle(holder), real);
        CHECK(registry.Dispatch<AuraApplyHook>(kForm, ctx).IsContinue());
        CHECK(paladin.GetSpellAuraHolderMap().empty());
    }

    // An aura whose caster cannot be found is the row's no matter: it reads no caster.
    AuraApplyContext orphan(paladin, NULL, SpellRow(row, kForm), AuraHandle(holder), true);
    CHECK(registry.Dispatch<AuraApplyHook>(kForm, orphan).IsContinue());

    // The pre-hit row takes the second effect off the hit's mask (86760, the spell the client's data lacks) and keeps
    // the summon and the aura; a context built with no mask skips nothing and still answers.
    uint32 hitEffects =(1u << EFFECT_INDEX_0) | (1u << EFFECT_INDEX_1) | (1u << EFFECT_INDEX_2);
    PreHitContext hit(paladin, paladin, SpellRow(row, kForm), NULL, &hitEffects);
    registry.Dispatch<PreHitHook>(kForm, hit);
    CHECK_EQ(hitEffects, (1u << EFFECT_INDEX_0) | (1u << EFFECT_INDEX_2));

    PreHitContext bare(paladin, paladin, SpellRow(row, kForm), NULL);
    registry.Dispatch<PreHitHook>(kForm, bare);
    CHECK_EQ(hitEffects, (1u << EFFECT_INDEX_0) | (1u << EFFECT_INDEX_2));
}
