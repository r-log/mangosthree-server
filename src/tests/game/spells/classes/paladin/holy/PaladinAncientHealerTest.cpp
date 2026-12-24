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

/// Tests of spells/classes/paladin/holy/AncientHealer.cpp: the seven rows it registers (the Holy form's apply,
/// aura-remove and pet-death rows, the check-proc and on-proc rows of 86674, the target and effect-value rows of
/// 86678), in the game's table and the golden too; which events the five heals count (Paladin::AncientHealerCounts);
/// the check-proc row's answer for each; the on-proc row's refusals; the share the second effect heals for and the
/// word it reads; the units the target row takes off; and the rows of the form that end it. The unit tests' spell store
/// holds none of the spells and a stand-in has no guardian, so a cast lands nothing here: scenarios 2160 to 2163 read
/// the guardian, its heals and the end of the aura.

#include "support/TestHarness.h"
#include "support/SpellHandlerGolden.h"
#include "spells/classes/paladin/holy/AncientHealer.h"
#include "spells/classes/paladin/protection/GuardianOfAncientKings.h"
#include "spells/SpellCooldownMgr.h"
#include "spells/data/SpellMgr.h"
#include "game/spells/classes/paladin/PaladinTestHelpers.h"
#include "spells/hooks/AuraApplyHook.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/AuraRemoveHook.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/EffectValueHook.h"
#include "spells/hooks/OnProcHook.h"
#include "spells/hooks/PetDeathHook.h"
#include "spells/hooks/SelectTargetsHook.h"

#include <cstddef>
#include <list>
#include <utility>

using namespace PaladinTests;

namespace
{
    // The Holy form, the aura it gives, the guardian's heal (Spell.dbc) and the six heals the aura repeats.
    uint32 const kForm = 86669;
    uint32 const kAura = 86674;
    uint32 const kLight = 86678;
    // The target mode of the first effect: UNIT_TARGET_ALLY.
    uint32 const kAllyTarget = 21;
    uint32 const kRepeated[] = { 25914, 635, 19750, 82326, 85673, 633 };

    // The check-proc row's answer for an event of `procSpellId` (0: none) with `flags`, `extra` and `damage`: 1 for
    // Return(true), 0 for Return(false), -1 for anything else.
    int CheckAnswer(SpellHandlerRegistry& registry, BareCreature& owner, BareCreature& victim, uint32 procSpellId,
                    uint32 flags, uint32 extra, uint32 damage)
    {
        SpellRowStorage auraStorage;
        SpellRowStorage procStorage;
        SpellEntry const& aura = SpellRow(auraStorage, kAura);
        SpellEntry const* procSpell = procSpellId ? &SpellRow(procStorage, procSpellId) : NULL;
        HolderStorage holderStorage;
        CheckProcContext ctx(owner, &victim, aura, AuraHandle(EmptyHolder(holderStorage)), procSpell, flags, extra,
                             damage);
        SpellHandlerOutcome<bool> const outcome = registry.Dispatch<CheckProcHook>(kAura, ctx);
        if (!outcome.IsReturn())
        {
            return -1;
        }
        return outcome.GetValue() ? 1 : 0;
    }

    // The on-proc row's answer at the aura's effect `eff` for a heal of `damage`: 1 for Return(SPELL_AURA_PROC_OK), 0
    // for CANT_TRIGGER, -1 for any other outcome; `used` is the holder's word after it.
    int ProcAnswer(SpellHandlerRegistry& registry, BareCreature& owner, BareCreature* victim, SpellEffectIndex eff,
                   uint32 damage, int32& used)
    {
        SpellRowStorage auraStorage;
        SpellRowStorage procStorage;
        SpellEntry const& aura = SpellRow(auraStorage, kAura);
        SpellEntry const& procSpell = SpellRow(procStorage, 19750);
        HolderStorage holderStorage;
        SpellAuraHolder& holder = EmptyHolder(holderStorage);
        SpellCooldownMgr cooldowns;
        OnProcContext ctx(owner, victim, aura, eff, AuraHandle(holder), &procSpell, PROC_FLAG_SUCCESSFUL_POSITIVE_SPELL,
                          PROC_EX_NORMAL_HIT, damage, 0, ObjectGuid(), 0, NULL, cooldowns);
        SpellHandlerOutcome<SpellAuraProcResult> const outcome = registry.Dispatch<OnProcHook>(kAura, ctx);
        used = AuraHandle(holder).ScriptWord(EFFECT_INDEX_0);
        if (!outcome.IsReturn())
        {
            return -1;
        }
        SpellAuraProcResult const answer = outcome.GetValue();
        return answer == SPELL_AURA_PROC_CANT_TRIGGER ? 0 : answer == SPELL_AURA_PROC_OK ? 1 : -1;
    }
}

TEST(PaladinAncientHealer_TheFileHoldsItsSevenRowsInTheGameAndTheGolden)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Paladin::RegisterAncientHealer(registry), uint32(7));
    CHECK_EQ(registry.Count(), std::size_t(7));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(AuraApplyHook::Key), std::size_t(1));
    CHECK_EQ(registry.CountAt(AuraRemoveHook::Key), std::size_t(1));
    CHECK_EQ(registry.CountAt(PetDeathHook::Key), std::size_t(1));
    CHECK_EQ(registry.CountAt(CheckProcHook::Key), std::size_t(1));
    CHECK_EQ(registry.CountAt(OnProcHook::Key), std::size_t(1));
    CHECK_EQ(registry.CountAt(EffectValueHook::Key), std::size_t(1));
    CHECK_EQ(registry.CountAt(SelectTargetsHook::Key), std::size_t(1));

    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(registry.Find<AuraApplyHook>(kForm) != NULL);
    CHECK(registry.Find<AuraRemoveHook>(kForm) != NULL);
    CHECK(registry.Find<PetDeathHook>(kForm) != NULL);
    CHECK(registry.Find<CheckProcHook>(kAura) != NULL);
    CHECK(registry.Find<OnProcHook>(kAura) != NULL);
    CHECK(registry.Find<EffectValueHook>(kLight) != NULL);
    CHECK(registry.Find<SelectTargetsHook>(kLight) != NULL);
    CHECK(game.Find<AuraApplyHook>(kForm) == registry.Find<AuraApplyHook>(kForm));
    CHECK(game.Find<AuraRemoveHook>(kForm) == registry.Find<AuraRemoveHook>(kForm));
    CHECK(game.Find<PetDeathHook>(kForm) == registry.Find<PetDeathHook>(kForm));
    CHECK(game.Find<CheckProcHook>(kAura) == registry.Find<CheckProcHook>(kAura));
    CHECK(game.Find<OnProcHook>(kAura) == registry.Find<OnProcHook>(kAura));
    CHECK(game.Find<EffectValueHook>(kLight) == registry.Find<EffectValueHook>(kLight));
    CHECK(game.Find<SelectTargetsHook>(kLight) == registry.Find<SelectTargetsHook>(kLight));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AuraApplyHook::Key), kForm)));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AuraRemoveHook::Key), kForm)));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(PetDeathHook::Key), kForm)));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(CheckProcHook::Key), kAura)));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(OnProcHook::Key), kAura)));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(EffectValueHook::Key), kLight)));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(SelectTargetsHook::Key), kLight)));

    // The form has no pre-hit row (it holds only the summon and a dummy aura), the aura no apply or remove row, and the
    // heal no proc row: it is cast by the proc of the aura and starts none.
    CHECK(game.Find<AuraApplyHook>(kAura) == NULL);
    CHECK(game.Find<AuraRemoveHook>(kAura) == NULL);
    CHECK(game.Find<OnProcHook>(kLight) == NULL);
    CHECK(game.Find<CheckProcHook>(kLight) == NULL);
    CHECK(game.Find<CheckProcHook>(kForm) == NULL);

    // The form is the one the dispatch of Guardian of Ancient Kings casts for a Holy paladin.
    CHECK_EQ(Paladin::GUARDIAN_HOLY, kForm);
}

TEST(PaladinAncientHealer_TheSixHealsAreTheFiveSingleTargetHealsAndLayOnHands)
{
    for (uint32 spellId : kRepeated)
    {
        CHECK(Paladin::AncientHealerRepeats(spellId));
        CHECK(Paladin::AncientHealerCounts(spellId, false, true));
    }

    // Light of Dawn, Holy Radiance and its pulse, Beacon of Light's copy, Protector of the Innocent's heal (rank 3),
    // Enlightened Judgements' two heals, the guardian's own heal, Holy Shock itself (the cast, whose heal is 25914),
    // Judgement and the white swing do not.
    for (uint32 spellId : { 85222u, 82327u, 86452u, 53652u, 94289u, 87188u, 87189u, kLight, 20473u, 20271u, 0u,
                            kAura, kForm })
    {
        CHECK(!Paladin::AncientHealerRepeats(spellId));
        CHECK(!Paladin::AncientHealerCounts(spellId, false, true));
    }
}

TEST(PaladinAncientHealer_AHealOverTimeAndAnEventThatIsNoHitAreNoneOfTheFive)
{
    for (uint32 spellId : kRepeated)
    {
        CHECK(!Paladin::AncientHealerCounts(spellId, true, true));      // periodic
        CHECK(!Paladin::AncientHealerCounts(spellId, false, false));    // a cast end or a miss
        CHECK(!Paladin::AncientHealerCounts(spellId, true, false));
    }
}

TEST(PaladinAncientHealer_TheCheckProcRowTakesTheHitOfAHealThatHealedAndDropsEveryOtherEvent)
{
    SpellHandlerRegistry registry;
    Paladin::RegisterAncientHealer(registry);
    BareCreature paladin;
    paladin.Be(50249, 2);
    BareCreature friendUnit;
    friendUnit.Be(50249, 3);
    uint32 const flag = PROC_FLAG_SUCCESSFUL_POSITIVE_SPELL;

    // The hit of each of the six, a normal one or a critical one, and a heal on himself (the victim is the paladin).
    for (uint32 spellId : kRepeated)
    {
        CHECK_EQ(CheckAnswer(registry, paladin, friendUnit, spellId, flag, PROC_EX_NORMAL_HIT, 5000), 1);
        CHECK_EQ(CheckAnswer(registry, paladin, friendUnit, spellId, flag, PROC_EX_CRITICAL_HIT, 9000), 1);
        CHECK_EQ(CheckAnswer(registry, paladin, paladin, spellId, flag, PROC_EX_NORMAL_HIT, 5000), 1);
    }

    // A heal that healed for nothing, the cast end of a heal, a tick, no spell, and the heals that are not the five.
    CHECK_EQ(CheckAnswer(registry, paladin, friendUnit, 19750, flag, PROC_EX_NORMAL_HIT, 0), 0);
    CHECK_EQ(CheckAnswer(registry, paladin, friendUnit, 19750, flag, PROC_EX_CAST_END, 5000), 0);
    CHECK_EQ(CheckAnswer(registry, paladin, friendUnit, 19750, flag | PROC_FLAG_ON_DO_PERIODIC, PROC_EX_NORMAL_HIT,
                         5000), 0);
    CHECK_EQ(CheckAnswer(registry, paladin, friendUnit, 0, flag, PROC_EX_NORMAL_HIT, 5000), 0);
    for (uint32 spellId : { 85222u, 82327u, 86452u, 53652u, 94289u, 87189u, kLight })
    {
        CHECK_EQ(CheckAnswer(registry, paladin, friendUnit, spellId, flag, PROC_EX_NORMAL_HIT, 5000), 0);
    }
}

TEST(PaladinAncientHealer_TheOnProcRowRepeatsNothingWithNoGuardianAndCountsNothing)
{
    SpellHandlerRegistry registry;
    Paladin::RegisterAncientHealer(registry);
    BareCreature paladin;
    paladin.Be(50249, 4);
    BareCreature friendUnit;
    friendUnit.Be(50249, 5);
    int32 used = -1;

    // A stand-in has no guardian (the unit finds one by its entry among its minions): the heal is repeated by nobody
    // and the holder's count stays 0. The same for any other effect, a heal of 0 and an event with no healed unit.
    CHECK_EQ(ProcAnswer(registry, paladin, &friendUnit, EFFECT_INDEX_0, 5000, used), 0);
    CHECK_EQ(used, 0);
    CHECK_EQ(ProcAnswer(registry, paladin, &friendUnit, EFFECT_INDEX_1, 5000, used), 0);
    CHECK_EQ(used, 0);
    CHECK_EQ(ProcAnswer(registry, paladin, &friendUnit, EFFECT_INDEX_2, 5000, used), 0);
    CHECK_EQ(ProcAnswer(registry, paladin, &friendUnit, EFFECT_INDEX_0, 0, used), 0);
    CHECK_EQ(ProcAnswer(registry, paladin, NULL, EFFECT_INDEX_0, 5000, used), 0);
    CHECK_EQ(used, 0);
}

TEST(PaladinAncientHealer_TheAlliesTakeATenthOfTheWholeHealAndTheAuraIsSpentAtTheFifth)
{
    CHECK_EQ(Paladin::AncientHealerShare(10), 1);
    CHECK_EQ(Paladin::AncientHealerShare(19), 1);
    CHECK_EQ(Paladin::AncientHealerShare(15000), 1500);
    CHECK_EQ(Paladin::AncientHealerShare(15009), 1500);
    CHECK_EQ(Paladin::AncientHealerShare(2147483647), 214748364);
    CHECK_EQ(Paladin::AncientHealerShare(9), 0);
    CHECK_EQ(Paladin::AncientHealerShare(0), 0);
    CHECK_EQ(Paladin::AncientHealerShare(-50), 0);

    for (int32 used = 0; used < 5; ++used)
    {
        CHECK(!Paladin::AncientHealerSpent(used));
    }
    for (int32 used : { 5, 6, 100 })
    {
        CHECK(Paladin::AncientHealerSpent(used));
    }
}

TEST(PaladinAncientHealer_TheEffectValueRowKeepsTheFirstEffectsAmountAndHealsTheAlliesATenthOfIt)
{
    SpellHandlerRegistry registry;
    Paladin::RegisterAncientHealer(registry);
    BareCreature paladin;
    paladin.Be(50249, 6);
    BareCreature target;
    target.Be(50249, 7);
    BareCreature ally;
    ally.Be(50249, 8);
    SpellRowStorage row;

    // The first effect writes its value to the cast's word and leaves it as it is; the second takes a tenth of the
    // word, whatever it held; the third is none of the row's.
    int32 word = 0;
    int32 first = 14250;
    EffectValueContext healed(paladin, &target, SpellRow(row, kLight), EFFECT_INDEX_0, first, NULL, &word);
    CHECK(registry.Dispatch<EffectValueHook>(kLight, healed).IsContinue());
    CHECK_EQ(first, 14250);
    CHECK_EQ(word, 14250);

    int32 second = 1;
    EffectValueContext around(paladin, &ally, SpellRow(row, kLight), EFFECT_INDEX_1, second, NULL, &word);
    CHECK(registry.Dispatch<EffectValueHook>(kLight, around).IsContinue());
    CHECK_EQ(second, 1425);
    CHECK_EQ(word, 14250);

    int32 third = 7;
    EffectValueContext other(paladin, &ally, SpellRow(row, kLight), EFFECT_INDEX_2, third, NULL, &word);
    CHECK(registry.Dispatch<EffectValueHook>(kLight, other).IsContinue());
    CHECK_EQ(third, 7);
    CHECK_EQ(word, 14250);

    // A cast whose first effect healed nothing leaves the word at 0 and the allies with nothing.
    int32 emptyWord = 0;
    int32 empty = 1;
    EffectValueContext none(paladin, &ally, SpellRow(row, kLight), EFFECT_INDEX_1, empty, NULL, &emptyWord);
    registry.Dispatch<EffectValueHook>(kLight, none);
    CHECK_EQ(empty, 0);
}

TEST(PaladinAncientHealer_TheTargetRowTakesTheHealedUnitOffTheSecondEffectsAreaAndNothingElse)
{
    SpellHandlerRegistry registry;
    Paladin::RegisterAncientHealer(registry);
    BareCreature paladin;
    paladin.Be(50249, 9);
    BareCreature target;
    target.Be(50249, 10);
    BareCreature beside;
    beside.Be(50249, 11);
    BareCreature other;
    other.Be(50249, 12);
    SpellRowStorage row;
    uint32 maxTargets = 0;

    // The second effect's list: the unit the cast names goes, the allies stay in their order.
    std::list<Unit*> area = { &beside, &target, &other };
    SelectTargetsContext second(paladin, SpellRow(row, kLight), EFFECT_INDEX_1, TARGET_ALL_FRIENDLY_UNITS_IN_AREA, area,
                                maxTargets, &target);
    CHECK(registry.Dispatch<SelectTargetsHook>(kLight, second).IsContinue());
    CHECK_EQ(area.size(), std::size_t(2));
    CHECK(area.front() == &beside);
    CHECK(area.back() == &other);

    // The first effect's list is the unit alone and stays; so does a cast that names no unit.
    std::list<Unit*> first = { &target };
    SelectTargetsContext firstEffect(paladin, SpellRow(row, kLight), EFFECT_INDEX_0, kAllyTarget, first,
                                     maxTargets, &target);
    registry.Dispatch<SelectTargetsHook>(kLight, firstEffect);
    CHECK_EQ(first.size(), std::size_t(1));

    std::list<Unit*> unnamed = { &beside, &target };
    SelectTargetsContext noTarget(paladin, SpellRow(row, kLight), EFFECT_INDEX_1, TARGET_ALL_FRIENDLY_UNITS_IN_AREA,
                                  unnamed, maxTargets);
    registry.Dispatch<SelectTargetsHook>(kLight, noTarget);
    CHECK_EQ(unnamed.size(), std::size_t(2));
}

TEST(PaladinAncientHealer_TheFormsRowsAnswerContinueAndTakeNothingFromAUnitThatHoldsNoForm)
{
    SpellHandlerRegistry registry;
    Paladin::RegisterAncientHealer(registry);
    BareCreature paladin;
    paladin.Be(50249, 13);
    BareCreature guardian;
    guardian.Be(46499, 14);
    SpellRowStorage row;
    HolderStorage storage;
    SpellAuraHolder& holder = EmptyHolder(storage);

    // The call before the stacking checks casts nothing; the call after it casts the aura at the paladin, and the unit
    // tests' spell store lacks it, so no holder lands. Both answer Continue.
    for (bool real : { false, true })
    {
        AuraApplyContext ctx(paladin, &paladin, SpellRow(row, kForm), AuraHandle(holder), real);
        CHECK(registry.Dispatch<AuraApplyHook>(kForm, ctx).IsContinue());
        CHECK(paladin.Auras().GetSpellAuraHolderMap().empty());
    }

    // Any removal of the form takes the aura off the paladin; one that holds none changes nothing.
    for (AuraRemoveMode mode : { AURA_REMOVE_BY_DEFAULT, AURA_REMOVE_BY_EXPIRE, AURA_REMOVE_BY_CANCEL,
                                 AURA_REMOVE_BY_DEATH })
    {
        AuraRemoveContext ctx(paladin, &paladin, SpellRow(row, kForm), AuraHandle(holder), mode);
        CHECK(registry.Dispatch<AuraRemoveHook>(kForm, ctx).IsContinue());
        CHECK(paladin.Auras().GetSpellAuraHolderMap().empty());
    }

    // The guardian's death: no owner found, and an owner who holds no form, change nothing.
    PetDeathContext ownerless(guardian, NULL, SpellRow(row, kForm));
    CHECK(registry.Dispatch<PetDeathHook>(kForm, ownerless).IsContinue());
    PetDeathContext formless(guardian, &paladin, SpellRow(row, kForm));
    CHECK(registry.Dispatch<PetDeathHook>(kForm, formless).IsContinue());
    CHECK(paladin.Auras().GetSpellAuraHolderMap().empty());
}
