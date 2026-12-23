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

/// Tests of spells/classes/paladin/retribution/Repentance.cpp: the one row it registers (the check-proc row of 20066),
/// in the game's table and the golden too; which events leave the stun on (Censure's and a disease's) and which wake
/// its target (every other damage, a melee hit; a heal is no damage and wakes none); and the row's answer for each:
/// Return false for an event that keeps it (the engine then spends no charge) and Continue for the rest, never Return
/// true (the row only narrows the engine's proc). The disease is a spell of the test's stores, whose categories row
/// names the dispel type. The stun in play, a Censure tick on it and the 6 s on a player are scenario 2091's.

#include "support/TestHarness.h"
#include "support/SpellHandlerGolden.h"
#include "data/dbc/DBCStores.h"
#include "spells/classes/paladin/retribution/Repentance.h"
#include "spells/data/SpellMgr.h"
#include "game/spells/classes/paladin/PaladinTestHelpers.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/OnProcHook.h"

#include <cstddef>
#include <utility>

using namespace PaladinTests;

namespace
{
    // Repentance and the hit of Censure (31803), Seal of Truth's damage over time (Spell.dbc).
    uint32 const kRepentance = 20066;

    // Spells of the test: a disease and a poison, each by a categories row of the test's store with the dispel type;
    // a plain damage spell with no categories row at all. Ids from the test range of this PR (95030 to 95039).
    uint32 const kDiseaseCategories = 95030;
    uint32 const kPoisonCategories = 95031;
    uint32 const kDisease = 95032;
    uint32 const kPoison = 95033;
    uint32 const kPlainHit = 95034;

    SpellCategoriesEntry s_diseaseCategories;
    SpellCategoriesEntry s_poisonCategories;

    // Puts the two categories rows into the store.
    void StoreCategories()
    {
        s_diseaseCategories = SpellCategoriesEntry();
        s_diseaseCategories.DispelType = DISPEL_DISEASE;
        sSpellCategoriesStore.SetEntry(kDiseaseCategories, &s_diseaseCategories);
        s_poisonCategories = SpellCategoriesEntry();
        s_poisonCategories.DispelType = DISPEL_POISON;
        sSpellCategoriesStore.SetEntry(kPoisonCategories, &s_poisonCategories);
    }

    // Takes them out of the store again.
    void ForgetCategories()
    {
        sSpellCategoriesStore.SetEntry(kDiseaseCategories, NULL);
        sSpellCategoriesStore.SetEntry(kPoisonCategories, NULL);
    }

    // A bare row of `spellId` whose categories row is `categoriesId` (0: none).
    SpellEntry const& RowWithCategories(SpellRowStorage& storage, uint32 spellId, uint32 categoriesId)
    {
        SpellRow(storage, spellId);
        SpellEntry* row = reinterpret_cast<SpellEntry*>(storage.bytes);
        row->CategoriesID = categoriesId;
        return *row;
    }

    // The check-proc row's answer for an event of `procSpell` (NULL: a melee event) on the stun's holder, with the
    // event's proc flags `flag`: 1 for Return(true), 0 for Return(false), -1 for Continue.
    int AnswerFlagged(SpellHandlerRegistry& registry, SpellEntry const* procSpell, uint32 flag)
    {
        BareCreature owner;
        owner.Be(50249, 5);
        BareCreature attacker;
        attacker.Be(50249, 6);
        SpellRowStorage storage;
        HolderStorage holderStorage;
        CheckProcContext ctx(owner, &attacker, SpellRow(storage, kRepentance), AuraHandle(EmptyHolder(holderStorage)),
                             procSpell, flag, PROC_EX_NORMAL_HIT, 1000);
        SpellHandlerOutcome<bool> const outcome = registry.Dispatch<CheckProcHook>(kRepentance, ctx);
        if (outcome.IsContinue())
        {
            return -1;
        }
        return outcome.IsReturn() && outcome.GetValue() ? 1 : 0;
    }

    // The same for a damaging event: the flags of a spell's hit taken or of a melee hit taken, with the flag every
    // damaging event of the engine carries.
    int Answer(SpellHandlerRegistry& registry, SpellEntry const* procSpell)
    {
        uint32 const hit = procSpell ? uint32(PROC_FLAG_TAKEN_NEGATIVE_SPELL_HIT) : uint32(PROC_FLAG_TAKEN_MELEE_HIT);
        return AnswerFlagged(registry, procSpell, hit | PROC_FLAG_TAKEN_ANY_DAMAGE);
    }
}

TEST(PaladinRepentance_TheFileHoldsItsOneRowInTheGameAndTheGolden)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Paladin::RegisterRepentance(registry), uint32(1));
    CHECK_EQ(registry.Count(), std::size_t(1));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(CheckProcHook::Key), std::size_t(1));
    CHECK(registry.Find<CheckProcHook>(kRepentance) != NULL);
    CHECK(SpellHandlerRegistry::Game().Find<CheckProcHook>(kRepentance) == registry.Find<CheckProcHook>(kRepentance));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(CheckProcHook::Key), kRepentance)));

    // Censure holds no row of its own, and the stun's other hooks stay the engine's.
    CHECK(registry.Find<CheckProcHook>(31803) == NULL);
    CHECK(registry.Find<OnProcHook>(kRepentance) == NULL);
    CHECK(!SpellHandlerGolden::Holds(std::make_pair(uint32(OnProcHook::Key), kRepentance)));
}

TEST(PaladinRepentance_CensureAndADiseaseLeaveItOnAndAnyOtherDamageWakesTheTarget)
{
    // Censure's tick keeps it, whatever its dispel type says (it holds none); a disease keeps it, whatever the spell.
    CHECK(Paladin::RepentanceKeptBy(31803, 0));
    CHECK(Paladin::RepentanceKeptBy(31803, DISPEL_MAGIC));
    CHECK(Paladin::RepentanceKeptBy(1234, DISPEL_DISEASE));
    CHECK(Paladin::RepentanceKeptBy(0, DISPEL_DISEASE));

    // Any other spell wakes him: no dispel type, a magic, a curse, a poison or an enrage one, and a melee event (no
    // spell: id 0, no dispel type).
    CHECK(!Paladin::RepentanceKeptBy(0, 0));
    CHECK(!Paladin::RepentanceKeptBy(20271, 0));
    CHECK(!Paladin::RepentanceKeptBy(1234, DISPEL_MAGIC));
    CHECK(!Paladin::RepentanceKeptBy(1234, DISPEL_CURSE));
    CHECK(!Paladin::RepentanceKeptBy(1234, DISPEL_POISON));
    CHECK(!Paladin::RepentanceKeptBy(1234, DISPEL_ENRAGE));
    // the ids next to Censure's are other spells
    CHECK(!Paladin::RepentanceKeptBy(31802, 0));
    CHECK(!Paladin::RepentanceKeptBy(31804, 0));
}

TEST(PaladinRepentance_TheRowRefusesAnEventOfCensureOrADiseaseAndLetsEveryOtherGoOn)
{
    StoreCategories();
    SpellHandlerRegistry registry;
    Paladin::RegisterRepentance(registry);

    // Censure's tick (31803) and a disease's (the categories row names the dispel type): refused, the charge kept.
    SpellRowStorage censure;
    CHECK_EQ(Answer(registry, &RowWithCategories(censure, 31803, 0)), 0);
    SpellRowStorage disease;
    CHECK_EQ(Answer(registry, &RowWithCategories(disease, kDisease, kDiseaseCategories)), 0);

    // A poison, a plain hit and a melee swing go on to the engine's proc handling, which spends the charge.
    SpellRowStorage poison;
    CHECK_EQ(Answer(registry, &RowWithCategories(poison, kPoison, kPoisonCategories)), -1);
    SpellRowStorage plain;
    CHECK_EQ(Answer(registry, &RowWithCategories(plain, kPlainHit, 0)), -1);
    SpellRowStorage judgement;
    CHECK_EQ(Answer(registry, &RowWithCategories(judgement, 31804, 0)), -1);
    CHECK_EQ(Answer(registry, NULL), -1);
    ForgetCategories();
}

TEST(PaladinRepentance_AHealIsNoDamageAndKeepsTheStunWhateverItsSpell)
{
    SpellHandlerRegistry registry;
    Paladin::RegisterRepentance(registry);

    // A direct heal and an area heal taken (the stun's proc flags hold both positive spell hits, and no heal carries
    // the flag every damaging event does): refused, the charge kept, for a spell with no categories row.
    SpellRowStorage heal;
    CHECK_EQ(AnswerFlagged(registry, &RowWithCategories(heal, kPlainHit, 0), PROC_FLAG_TAKEN_POSITIVE_SPELL), 0);
    SpellRowStorage areaHeal;
    CHECK_EQ(AnswerFlagged(registry, &RowWithCategories(areaHeal, kPlainHit, 0), PROC_FLAG_TAKEN_POSITIVE_AOE), 0);

    // The same spell as a damaging hit goes on, so the refusal is the event's and not the spell's.
    SpellRowStorage damage;
    CHECK_EQ(Answer(registry, &RowWithCategories(damage, kPlainHit, 0)), -1);
}
