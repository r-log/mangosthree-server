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

/// Tests of spells/classes/paladin/retribution/AncientKings.cpp: the nine rows it registers (the form's apply, pre-hit,
/// aura-remove and pet-death rows, the check-proc row of Ancient Crusader, the on-proc rows of its two auras, and the
/// target and done rows of Ancient Fury), in the game's table and the golden too; the proc gates (an event that dealt
/// damage gives a stack; an event of no damage, a hit an absorb took whole, Consecration's tick and Fury's hit give
/// none); the check-proc row's answer for each; the on-proc rows' answers; the apply row's answer at both calls and
/// the pre-hit row's change of the hit's effect mask (it takes the form's second effect, the spell the client's data
/// lacks, off the hit and nothing else); the gates of the form's end (the removal's mode, a paladin dead or out of the
/// world, no stacks); the pet-death row; the units Fury's target row keeps and the count it writes; the share its done
/// row multiplies by; and Paladin::CountsInSplit. The unit tests' spell store holds none of the spells, so a cast
/// lands nothing here; scenarios 2080, 2081 and 2082 read the guardian, the stacks and the Fury.

#include "support/TestHarness.h"
#include "support/SpellHandlerGolden.h"
#include "spells/classes/paladin/retribution/AncientKings.h"
#include "spells/classes/paladin/protection/GuardianOfAncientKings.h"
#include "spells/SpellCooldownMgr.h"
#include "spells/data/SpellMgr.h"
#include "game/spells/classes/paladin/PaladinTestHelpers.h"
#include "spells/hooks/AuraApplyHook.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/AuraRemoveHook.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/DamageDoneHook.h"
#include "spells/hooks/OnProcHook.h"
#include "spells/hooks/PetDeathHook.h"
#include "spells/hooks/PreHitHook.h"
#include "spells/hooks/SelectTargetsHook.h"

#include <cmath>
#include <cstddef>
#include <list>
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
    // Ancient Fury, the spell the form's end casts.
    uint32 const kFury = 86704;

    // A bare creature with a creature type of its own (a bare creature has no template to read it from) that can be
    // made dead: the paladin, the enemies and the critter of the tests of the form's end.
    class FoeCreature : public BareCreature
    {
        public:
            uint32 GetCreatureType() const override { return m_type; }

            void BeOfType(uint32 type) { m_type = type; }

            void Die() { m_deathState = DEAD; }

        private:
            uint32 m_type = CREATURE_TYPE_HUMANOID;
    };

    // Puts a holder of `spellId` that `caster` cast, with `stacks` stacks, in `unit`'s holder map, the way an aura he
    // holds stands there (the holder has no aura and no target: nothing is applied or removed through it).
    SpellAuraHolder& HoldStacks(Unit& unit, uint32 spellId, Unit const& caster, uint32 stacks, HolderStorage& storage)
    {
        SpellAuraHolder& holder = EmptyHolder(storage);
        holder.SetLoadedState(caster.GetObjectGuid(), ObjectGuid(), stacks, 0, 0, 0);
        unit.Auras().GetSpellAuraHolderMap().insert(std::make_pair(spellId, &holder));
        return holder;
    }

    // Writes `attributes` to the second attribute word of a spell row `SpellRow` made (the row is the storage's).
    void SetSecondAttributes(SpellRowStorage& storage, uint32 attributes)
    {
        reinterpret_cast<SpellEntry*>(storage.bytes)->AttributesExB = attributes;
    }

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

TEST(PaladinAncientKings_TheFileHoldsItsNineRowsInTheGameAndTheGolden)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Paladin::RegisterAncientKings(registry), uint32(9));
    CHECK_EQ(registry.Count(), std::size_t(9));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(AuraApplyHook::Key), std::size_t(1));
    CHECK_EQ(registry.CountAt(PreHitHook::Key), std::size_t(1));
    CHECK_EQ(registry.CountAt(CheckProcHook::Key), std::size_t(1));
    CHECK_EQ(registry.CountAt(OnProcHook::Key), std::size_t(2));
    CHECK_EQ(registry.CountAt(AuraRemoveHook::Key), std::size_t(1));
    CHECK_EQ(registry.CountAt(PetDeathHook::Key), std::size_t(1));
    CHECK_EQ(registry.CountAt(SelectTargetsHook::Key), std::size_t(1));
    CHECK_EQ(registry.CountAt(DamageDoneHook::Key), std::size_t(1));
    CHECK(registry.Find<AuraApplyHook>(kForm) != NULL);
    CHECK(registry.Find<PreHitHook>(kForm) != NULL);
    CHECK(registry.Find<CheckProcHook>(kPaladinAura) != NULL);
    CHECK(registry.Find<OnProcHook>(kPaladinAura) != NULL);
    CHECK(registry.Find<OnProcHook>(kGuardianAura) != NULL);
    CHECK(registry.Find<AuraRemoveHook>(kForm) != NULL);
    CHECK(registry.Find<PetDeathHook>(kForm) != NULL);
    CHECK(registry.Find<SelectTargetsHook>(kFury) != NULL);
    CHECK(registry.Find<DamageDoneHook>(kFury) != NULL);

    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(game.Find<AuraApplyHook>(kForm) == registry.Find<AuraApplyHook>(kForm));
    CHECK(game.Find<PreHitHook>(kForm) == registry.Find<PreHitHook>(kForm));
    CHECK(game.Find<CheckProcHook>(kPaladinAura) == registry.Find<CheckProcHook>(kPaladinAura));
    CHECK(game.Find<OnProcHook>(kPaladinAura) == registry.Find<OnProcHook>(kPaladinAura));
    CHECK(game.Find<OnProcHook>(kGuardianAura) == registry.Find<OnProcHook>(kGuardianAura));
    CHECK(game.Find<AuraRemoveHook>(kForm) == registry.Find<AuraRemoveHook>(kForm));
    CHECK(game.Find<PetDeathHook>(kForm) == registry.Find<PetDeathHook>(kForm));
    CHECK(game.Find<SelectTargetsHook>(kFury) == registry.Find<SelectTargetsHook>(kFury));
    CHECK(game.Find<DamageDoneHook>(kFury) == registry.Find<DamageDoneHook>(kFury));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AuraApplyHook::Key), kForm)));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(PreHitHook::Key), kForm)));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(CheckProcHook::Key), kPaladinAura)));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(OnProcHook::Key), kPaladinAura)));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(OnProcHook::Key), kGuardianAura)));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AuraRemoveHook::Key), kForm)));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(PetDeathHook::Key), kForm)));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(SelectTargetsHook::Key), kFury)));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(DamageDoneHook::Key), kFury)));

    // The guardian's aura has no check-proc row (nothing but its guardian's swings reaches it), Ancient Power holds no
    // row at all (it is cast by the two on-proc rows), Ancient Fury holds only its target and done rows, and the
    // Protection form holds none of the form's kinds (the Holy form's rows are AncientHealer.cpp's).
    CHECK(game.Find<CheckProcHook>(kGuardianAura) == NULL);
    CHECK(!SpellHandlerGolden::Holds(std::make_pair(uint32(CheckProcHook::Key), kGuardianAura)));
    for (uint32 spellId : { kAncientPower, Paladin::GUARDIAN_PROTECTION })
    {
        CHECK(game.Find<AuraApplyHook>(spellId) == NULL);
        CHECK(game.Find<PreHitHook>(spellId) == NULL);
        CHECK(game.Find<CheckProcHook>(spellId) == NULL);
        CHECK(game.Find<OnProcHook>(spellId) == NULL);
        CHECK(game.Find<AuraRemoveHook>(spellId) == NULL);
        CHECK(game.Find<PetDeathHook>(spellId) == NULL);
        CHECK(!SpellHandlerGolden::Holds(std::make_pair(uint32(AuraApplyHook::Key), spellId)));
        CHECK(!SpellHandlerGolden::Holds(std::make_pair(uint32(PreHitHook::Key), spellId)));
        CHECK(!SpellHandlerGolden::Holds(std::make_pair(uint32(OnProcHook::Key), spellId)));
        CHECK(!SpellHandlerGolden::Holds(std::make_pair(uint32(AuraRemoveHook::Key), spellId)));
        CHECK(!SpellHandlerGolden::Holds(std::make_pair(uint32(PetDeathHook::Key), spellId)));
    }
    CHECK(game.Find<AuraApplyHook>(kFury) == NULL);
    CHECK(game.Find<CheckProcHook>(kFury) == NULL);
    CHECK(game.Find<OnProcHook>(kFury) == NULL);
    CHECK(game.Find<AuraRemoveHook>(kFury) == NULL);
    CHECK(game.Find<PetDeathHook>(kFury) == NULL);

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

    // Every spell and a white swing may give a stack but Consecration's tick and Ancient Fury's own hits.
    CHECK(!Paladin::AncientPowerCountsSpell(kTick));
    CHECK(!Paladin::AncientPowerCountsSpell(kFury));
    for (uint32 spellId : { 0u, kCrusaderStrike, kHolyWrath, 20271u, 31804u, 85256u, 42463u, 20424u, 96172u, 26573u })
    {
        CHECK(Paladin::AncientPowerCountsSpell(spellId));
    }
}

TEST(PaladinAncientKings_TheCheckProcRowDropsTheTickAndFuryAndLetsEveryOtherEventGoOn)
{
    SpellHandlerRegistry registry;
    Paladin::RegisterAncientKings(registry);
    BareCreature paladin;
    paladin.Be(50249, 2);
    BareCreature camel;
    camel.Be(50249, 3);

    // The tick and Ancient Fury's hit are dropped (the second starts the paladin's procs while his stacks are read, and
    // no hit of it counts); a white swing (no spell), Crusader Strike, Holy Wrath, a seal's extra hit and the others go
    // on to the engine's proc handling, which accepts the aura's own proc flags (Continue, never Return(true)).
    CHECK_EQ(CheckProcAnswer(registry, paladin, camel, kTick), 0);
    CHECK_EQ(CheckProcAnswer(registry, paladin, camel, kFury), 0);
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
    CHECK(paladin.Auras().GetSpellAuraHolderMap().empty());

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
        CHECK(paladin.Auras().GetSpellAuraHolderMap().empty());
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

TEST(PaladinAncientKings_TheFuryIsCastForAnExpiryOrTheGuardiansDeathOfALivingPaladinWithStacks)
{
    // The two removals the form's end answers: the 30 s running out, and the cancel the guardian's death makes.
    for (AuraRemoveMode mode : { AURA_REMOVE_BY_EXPIRE, AURA_REMOVE_BY_CANCEL })
    {
        CHECK(Paladin::AncientFuryUnleashed(mode, true, true, 1));
        CHECK(Paladin::AncientFuryUnleashed(mode, true, true, 20));

        // No stacks, a dead paladin, a paladin out of the world: nothing is cast.
        CHECK(!Paladin::AncientFuryUnleashed(mode, true, true, 0));
        CHECK(!Paladin::AncientFuryUnleashed(mode, false, true, 20));
        CHECK(!Paladin::AncientFuryUnleashed(mode, true, false, 20));
        CHECK(!Paladin::AncientFuryUnleashed(mode, false, false, 20));
    }

    // Every other removal casts nothing: the map change (a plain removal, the interrupt flag of the form), his death,
    // a replacement, a dispel, the saves and the rest.
    for (AuraRemoveMode mode : { AURA_REMOVE_BY_DEFAULT, AURA_REMOVE_BY_STACK, AURA_REMOVE_BY_DISPEL,
                                 AURA_REMOVE_BY_DEATH, AURA_REMOVE_BY_DELETE, AURA_REMOVE_BY_SHIELD_BREAK,
                                 AURA_REMOVE_BY_TRACKING, AURA_REMOVE_BY_TARGET_LIMIT, AURA_REMOVE_BY_DAMAGE })
    {
        CHECK(!Paladin::AncientFuryUnleashed(mode, true, true, 20));
    }
}

TEST(PaladinAncientKings_TheEndRowOfTheFormAnswersContinueForEveryRemovalAndLeavesAPaladinWithNoStacksAlone)
{
    SpellHandlerRegistry registry;
    Paladin::RegisterAncientKings(registry);
    FoeCreature paladin;
    paladin.Be(50249, 20);
    SpellRowStorage row;
    HolderStorage storage;
    SpellAuraHolder& form = EmptyHolder(storage);

    // A paladin who holds no Ancient Power (no stacks, nothing to take off) casts nothing for any removal, and the
    // holder's boosts go on as they were (Continue). A stand-in is out of the world and the unit tests' spell store
    // lacks the Fury, so a cast would land nothing in any case: the map staying empty shows nothing was put on him.
    for (AuraRemoveMode mode : { AURA_REMOVE_BY_DEFAULT, AURA_REMOVE_BY_EXPIRE, AURA_REMOVE_BY_CANCEL,
                                 AURA_REMOVE_BY_DEATH })
    {
        AuraRemoveContext ctx(paladin, &paladin, SpellRow(row, kForm), AuraHandle(form), mode);
        CHECK(registry.Dispatch<AuraRemoveHook>(kForm, ctx).IsContinue());
        CHECK(paladin.Auras().GetSpellAuraHolderMap().empty());
    }
}

TEST(PaladinAncientKings_ThePetDeathRowTakesNothingOffAGuardianWithNoOwnerOrNoForm)
{
    SpellHandlerRegistry registry;
    Paladin::RegisterAncientKings(registry);
    FoeCreature guardian;
    guardian.Be(46506, 21);
    FoeCreature owner;
    owner.Be(50249, 22);
    SpellRowStorage row;

    // No owner found, and an owner who holds no form: nothing to take off.
    PetDeathContext ownerless(guardian, NULL, SpellRow(row, kForm));
    CHECK(registry.Dispatch<PetDeathHook>(kForm, ownerless).IsContinue());
    PetDeathContext formless(guardian, &owner, SpellRow(row, kForm));
    CHECK(registry.Dispatch<PetDeathHook>(kForm, formless).IsContinue());
    CHECK(owner.Auras().GetSpellAuraHolderMap().empty());

    // An owner who holds his own form: the row finds it and takes it off as a cancel through its unit. A stand-in
    // holder has none (it is the holder's target the removal goes through), so it stays here; the removal itself, the
    // Fury it casts and the end of the stacks are scenario 2082's.
    HolderStorage held;
    HoldStacks(owner, kForm, owner, 1, held);
    PetDeathContext owned(guardian, &owner, SpellRow(row, kForm));
    CHECK(registry.Dispatch<PetDeathHook>(kForm, owned).IsContinue());
    CHECK_EQ(owner.Auras().GetSpellAuraHolderMap().size(), std::size_t(1));

    // A form another caster cast is not the owner's: the row looks for his own.
    FoeCreature other;
    other.Be(50249, 23);
    FoeCreature bystander;
    bystander.Be(50249, 24);
    HolderStorage foreign;
    HoldStacks(bystander, kForm, other, 1, foreign);
    PetDeathContext notHis(guardian, &bystander, SpellRow(row, kForm));
    CHECK(registry.Dispatch<PetDeathHook>(kForm, notHis).IsContinue());
    CHECK_EQ(bystander.Auras().GetSpellAuraHolderMap().size(), std::size_t(1));
}

TEST(PaladinAncientKings_CountsInSplitTakesTheLivingNonCrittersTheCasterSeesAndNoOtherUnit)
{
    FoeCreature paladin;
    paladin.Be(50249, 30);
    FoeCreature foe;
    foe.Be(50249, 31);
    FoeCreature critter;
    critter.Be(50249, 32);
    critter.BeOfType(CREATURE_TYPE_CRITTER);
    FoeCreature corpse;
    corpse.Be(50249, 33);
    corpse.Die();
    SpellRowStorage storage;
    SpellEntry const& fury = SpellRow(storage, kFury);

    // A spell that asks for sight: the caster is his own (no sight line is asked of him), and a dead unit or a critter
    // fails before any sight line is asked. A living unit that is no critter, seen or not, needs a map's sight line,
    // which scenario 2082 reads.
    CHECK(Paladin::CountsInSplit(paladin, paladin, fury));
    CHECK(!Paladin::CountsInSplit(paladin, corpse, fury));
    CHECK(!Paladin::CountsInSplit(paladin, critter, fury));
    CHECK(!Paladin::CountsInSplit(corpse, corpse, fury));
    CHECK(!Paladin::CountsInSplit(critter, critter, fury));

    // A spell that ignores line of sight counts every living unit that is no critter, the caster included; of the
    // creature types only the critter is left out.
    SetSecondAttributes(storage, SPELL_ATTR_EX2_IGNORE_LOS);
    CHECK(Paladin::CountsInSplit(paladin, paladin, fury));
    CHECK(Paladin::CountsInSplit(paladin, foe, fury));
    CHECK(!Paladin::CountsInSplit(paladin, corpse, fury));
    CHECK(!Paladin::CountsInSplit(paladin, critter, fury));
    for (uint32 type : { uint32(CREATURE_TYPE_BEAST), uint32(CREATURE_TYPE_DEMON), uint32(CREATURE_TYPE_UNDEAD),
                         uint32(CREATURE_TYPE_ELEMENTAL), uint32(CREATURE_TYPE_MECHANICAL),
                         uint32(CREATURE_TYPE_NOT_SPECIFIED), uint32(CREATURE_TYPE_TOTEM) })
    {
        foe.BeOfType(type);
        CHECK(Paladin::CountsInSplit(paladin, foe, fury));
    }
}

TEST(PaladinAncientKings_TheTargetRowKeepsTheUnitsThatCountAndWritesTheirNumberToTheStacks)
{
    SpellHandlerRegistry registry;
    Paladin::RegisterAncientKings(registry);
    FoeCreature paladin;
    paladin.Be(50249, 40);
    FoeCreature first;
    first.Be(50249, 41);
    FoeCreature second;
    second.Be(50249, 42);
    FoeCreature critter;
    critter.Be(50249, 43);
    critter.BeOfType(CREATURE_TYPE_CRITTER);
    FoeCreature corpse;
    corpse.Be(50249, 44);
    corpse.Die();
    SpellRowStorage storage;
    SpellEntry const& fury = SpellRow(storage, kFury);
    SetSecondAttributes(storage, SPELL_ATTR_EX2_IGNORE_LOS);
    HolderStorage held;
    SpellAuraHolder& power = HoldStacks(paladin, kAncientPower, paladin, 10, held);

    // Two Camels, a critter, a dead unit and a null entry: the Camels are kept, in their order, the rest are taken off
    // the list and the count of the kept is the word of the paladin's own Ancient Power. The cut after the hook is as
    // the engine had it.
    std::list<Unit*> targets = { &first, &critter, NULL, &corpse, &second };
    uint32 maxTargets = 0;
    SelectTargetsContext ctx(paladin, fury, EFFECT_INDEX_0, TARGET_ALL_ENEMY_IN_AREA, targets, maxTargets);
    CHECK(registry.Dispatch<SelectTargetsHook>(kFury, ctx).IsContinue());
    CHECK_EQ(targets.size(), std::size_t(2));
    CHECK(targets.front() == &first);
    CHECK(targets.back() == &second);
    CHECK_EQ(maxTargets, uint32(0));
    CHECK_EQ(AuraHandle(power).ScriptWord(EFFECT_INDEX_0), int32(2));

    // An empty list writes 0, which the done row reads as one unit.
    std::list<Unit*> none;
    SelectTargetsContext empty(paladin, fury, EFFECT_INDEX_0, TARGET_ALL_ENEMY_IN_AREA, none, maxTargets);
    CHECK(registry.Dispatch<SelectTargetsHook>(kFury, empty).IsContinue());
    CHECK_EQ(AuraHandle(power).ScriptWord(EFFECT_INDEX_0), int32(0));

    // The effect's other fills (a second effect, a target mode that is not the area of enemies) are left alone: the
    // list as it was, the word as it was.
    AuraHandle(power).ScriptWord(EFFECT_INDEX_0) = 7;
    std::list<Unit*> untouched = { &critter, &corpse };
    SelectTargetsContext otherEffect(paladin, fury, EFFECT_INDEX_1, TARGET_ALL_ENEMY_IN_AREA, untouched, maxTargets);
    CHECK(registry.Dispatch<SelectTargetsHook>(kFury, otherEffect).IsContinue());
    CHECK_EQ(untouched.size(), std::size_t(2));
    SelectTargetsContext otherMode(paladin, fury, EFFECT_INDEX_0, 0, untouched, maxTargets);
    CHECK(registry.Dispatch<SelectTargetsHook>(kFury, otherMode).IsContinue());
    CHECK_EQ(untouched.size(), std::size_t(2));
    CHECK_EQ(AuraHandle(power).ScriptWord(EFFECT_INDEX_0), int32(7));

    // A paladin with no Ancient Power still has his list cut: nothing is written, nothing breaks.
    FoeCreature bare;
    bare.Be(50249, 45);
    std::list<Unit*> mixed = { &critter, &first };
    SelectTargetsContext bareCtx(bare, fury, EFFECT_INDEX_0, TARGET_ALL_ENEMY_IN_AREA, mixed, maxTargets);
    CHECK(registry.Dispatch<SelectTargetsHook>(kFury, bareCtx).IsContinue());
    CHECK_EQ(mixed.size(), std::size_t(1));
    CHECK(mixed.front() == &first);
}

TEST(PaladinAncientKings_TheDoneRowMultipliesByTheStacksOverTheUnitsTheSplitKept)
{
    // The share: the stacks over the units, a count below 1 (the word is 0 until the target row writes it) one unit.
    CHECK(std::fabs(Paladin::AncientFuryShare(20, 3) - 20.0f / 3.0f) < 1e-5f);
    CHECK(std::fabs(Paladin::AncientFuryShare(10, 3) - 10.0f / 3.0f) < 1e-5f);
    CHECK(std::fabs(Paladin::AncientFuryShare(20, 1) - 20.0f) < 1e-5f);
    CHECK(std::fabs(Paladin::AncientFuryShare(20, 0) - 20.0f) < 1e-5f);
    CHECK(std::fabs(Paladin::AncientFuryShare(20, -4) - 20.0f) < 1e-5f);
    CHECK(std::fabs(Paladin::AncientFuryShare(1, 1) - 1.0f) < 1e-5f);

    SpellHandlerRegistry registry;
    Paladin::RegisterAncientKings(registry);
    FoeCreature paladin;
    paladin.Be(50249, 50);
    FoeCreature camel;
    camel.Be(50249, 51);
    SpellRowStorage storage;
    SpellEntry const& fury = SpellRow(storage, kFury);

    // A paladin with no Ancient Power (the spell cast any other way) is left as he is.
    float done = 1.2f;
    {
        DamageDoneContext ctx(paladin, camel, fury, SPELL_DIRECT_DAMAGE, done);
        CHECK(registry.Dispatch<DamageDoneHook>(kFury, ctx).IsContinue());
    }
    CHECK(std::fabs(done - 1.2f) < 1e-6f);

    // 20 stacks among three units: 20 / 3 on the multiplier; 10 stacks among three with a multiplier of 1.2 make 4.
    HolderStorage held;
    SpellAuraHolder& power = HoldStacks(paladin, kAncientPower, paladin, 20, held);
    AuraHandle(power).ScriptWord(EFFECT_INDEX_0) = 3;
    done = 1.0f;
    {
        DamageDoneContext ctx(paladin, camel, fury, SPELL_DIRECT_DAMAGE, done);
        CHECK(registry.Dispatch<DamageDoneHook>(kFury, ctx).IsContinue());
    }
    CHECK(std::fabs(done - 20.0f / 3.0f) < 1e-5f);

    FoeCreature smaller;
    smaller.Be(50249, 52);
    HolderStorage tenHeld;
    SpellAuraHolder& ten = HoldStacks(smaller, kAncientPower, smaller, 10, tenHeld);
    AuraHandle(ten).ScriptWord(EFFECT_INDEX_0) = 3;
    done = 1.2f;
    {
        DamageDoneContext ctx(smaller, camel, fury, SPELL_DIRECT_DAMAGE, done);
        CHECK(registry.Dispatch<DamageDoneHook>(kFury, ctx).IsContinue());
    }
    CHECK(std::fabs(done - 4.0f) < 1e-5f);

    // A word not written yet (0) counts one unit: every stack.
    AuraHandle(power).ScriptWord(EFFECT_INDEX_0) = 0;
    done = 1.0f;
    {
        DamageDoneContext ctx(paladin, camel, fury, SPELL_DIRECT_DAMAGE, done);
        CHECK(registry.Dispatch<DamageDoneHook>(kFury, ctx).IsContinue());
    }
    CHECK(std::fabs(done - 20.0f) < 1e-5f);

    // Ancient Power another caster cast is not his: only his own holder is read.
    FoeCreature other;
    other.Be(50249, 53);
    FoeCreature stranger;
    stranger.Be(50249, 54);
    HolderStorage foreign;
    SpellAuraHolder& theirs = HoldStacks(stranger, kAncientPower, other, 20, foreign);
    AuraHandle(theirs).ScriptWord(EFFECT_INDEX_0) = 3;
    done = 1.0f;
    {
        DamageDoneContext ctx(stranger, camel, fury, SPELL_DIRECT_DAMAGE, done);
        CHECK(registry.Dispatch<DamageDoneHook>(kFury, ctx).IsContinue());
    }
    CHECK(std::fabs(done - 1.0f) < 1e-6f);
}
