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

/// Tests of spells/classes/paladin/retribution/Judgement.cpp: the three rows it registers, in the game's table and the
/// golden too, the bodies the cast-end row calls and their order, the judgement each seal casts (the third effect of
/// the seal's data: Truth's 31804, Righteousness' 20187, and 54158 for Justice and Insight, which name none), the
/// multiplier of Judgement of Truth at 0 to 5 stacks of Censure, what the rows answer on a bare caster, and the 18
/// spells of the paladin family the engine's old exception let start procs from an aura or an item
/// (Spells::TriggeredOrItemCastStartsProcs now names them by id). The casts of the judgements, the seal kept and the
/// stacks read from the victim's holders are scenarios 2025 and 2026's; what the cast-end row gives (the mana, the
/// Replenishment, the speed) is 2068 to 2070's.

#include "support/TestHarness.h"
#include "support/SpellHandlerGolden.h"
#include "spells/classes/paladin/retribution/Judgement.h"
#include "spells/classes/paladin/protection/JudgementsOfTheWise.h"
#include "spells/data/tables/ProcTables.h"
#include "game/spells/classes/paladin/PaladinTestHelpers.h"
#include "spells/hooks/AfterCastHook.h"
#include "spells/hooks/DamageDoneHook.h"
#include "spells/hooks/DummyEffectHook.h"

#include <cstddef>
#include <utility>
#include <vector>

using namespace PaladinTests;

namespace
{
    uint32 const JUDGEMENT_OF_TRUTH = 31804;
    uint32 const JUDGEMENT_OF_RIGHTEOUSNESS = 20187;
    uint32 const SEAL_JUDGEMENT = 54158;
}

TEST(PaladinJudgement_TheFileHoldsItsThreeRowsInTheGameAndTheGolden)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Paladin::RegisterJudgement(registry), uint32(3));
    CHECK_EQ(registry.Count(), std::size_t(3));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(DummyEffectHook::Key), std::size_t(1));
    CHECK_EQ(registry.CountAt(DamageDoneHook::Key), std::size_t(1));
    CHECK_EQ(registry.CountAt(AfterCastHook::Key), std::size_t(1));
    CHECK(registry.Find<DummyEffectHook>(JUDGEMENT) != NULL);
    CHECK(registry.Find<DamageDoneHook>(JUDGEMENT_OF_TRUTH) != NULL);
    CHECK(registry.Find<AfterCastHook>(JUDGEMENT) != NULL);

    // The game's table holds the same three bodies, and the golden the cast-end key.
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(game.Find<DummyEffectHook>(JUDGEMENT) == registry.Find<DummyEffectHook>(JUDGEMENT));
    CHECK(game.Find<DamageDoneHook>(JUDGEMENT_OF_TRUTH) == registry.Find<DamageDoneHook>(JUDGEMENT_OF_TRUTH));
    CHECK(game.Find<AfterCastHook>(JUDGEMENT) == registry.Find<AfterCastHook>(JUDGEMENT));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AfterCastHook::Key), JUDGEMENT)));

    // Nothing else of the judgements holds a row: not the other two judgements, not Judgement at the damage hook, not
    // Judgement of Truth at the effect hook, and the judgements hold no cast-end row (Judgement's is the one row that
    // calls the talents' bodies).
    for (uint32 spellId : { JUDGEMENT_OF_RIGHTEOUSNESS, SEAL_JUDGEMENT, JUDGEMENT_OF_TRUTH })
    {
        CHECK(registry.Find<DummyEffectHook>(spellId) == NULL);
        CHECK(registry.Find<AfterCastHook>(spellId) == NULL);
    }
    for (uint32 spellId : { JUDGEMENT_OF_RIGHTEOUSNESS, SEAL_JUDGEMENT, JUDGEMENT })
    {
        CHECK(registry.Find<DamageDoneHook>(spellId) == NULL);
    }
}

TEST(PaladinJudgement_TheCastEndRowCallsTheThreeTalentBodiesInTheirOrder)
{
    // Judgements of the Bold, Communion and Long Arm of the Law, in that order (the one row a key allows; the roll for
    // Divine Purpose follows them). Each is compared for equality with its function, never for difference: the linker
    // may fold two bodies that compile alike.
    std::vector<Paladin::JudgementAfterCastBody> const& bodies = Paladin::JudgementAfterCastBodies();
    CHECK_EQ(bodies.size(), std::size_t(3));
    CHECK(bodies[0] == &Paladin::JudgementsOfTheBoldAfter);
    CHECK(bodies[1] == &Paladin::CommunionAfter);
    CHECK(bodies[2] == &Paladin::LongArmOfTheLawAfter);
}

TEST(PaladinJudgement_TheTalentThatPaysForAJudgementUsedRunsBeforeTheLandedTest)
{
    // Judgements of the Wise pays for every Judgement used, landed or not: it is in the list that runs before the
    // test of a landed cast, and not in the list behind it, where Judgements of the Bold stays.
    std::vector<Paladin::JudgementAfterCastBody> const& used = Paladin::JudgementUsedBodies();
    CHECK_EQ(used.size(), std::size_t(1));
    CHECK(used[0] == &Paladin::JudgementsOfTheWiseAfter);
    for (Paladin::JudgementAfterCastBody body : Paladin::JudgementAfterCastBodies())
    {
        CHECK(body != &Paladin::JudgementsOfTheWiseAfter);
    }
}

TEST(PaladinJudgement_TheCastEndRowOfAPaladinWithNoTalentCastsNothingAndTheCastGoesOn)
{
    SpellHandlerRegistry registry;
    Paladin::RegisterJudgement(registry);
    BareCreature caster;
    caster.Be(50249, 2);
    BareCreature victim;
    victim.Be(50249, 3);
    SpellRowStorage storage;

    // a Judgement that landed and one that did not, by a caster with none of the three talents: the row answers
    // Continue and no aura lands on either unit. The talents' landed-only gate (enemiesHit above 0) is not proven
    // here: with no talent neither case casts anything, and every scenario's Judgement is forced clean.
    AfterCastContext landed(caster, SpellRow(storage, JUDGEMENT), 1, &victim, false, 0.0f, 0.0f, 0.0f, 0);
    CHECK(registry.Dispatch<AfterCastHook>(JUDGEMENT, landed).IsContinue());
    AfterCastContext avoided(caster, SpellRow(storage, JUDGEMENT), 0, &victim, false, 0.0f, 0.0f, 0.0f, 0);
    CHECK(registry.Dispatch<AfterCastHook>(JUDGEMENT, avoided).IsContinue());
    CHECK(caster.Auras().GetSpellAuraHolderMap().empty());
    CHECK(victim.Auras().GetSpellAuraHolderMap().empty());
}

TEST(PaladinJudgement_EachSealJudgesWithTheSpellItsThirdEffectNamesAndASealWithNoneWith54158)
{
    // Seal of Truth (31801) and Seal of Righteousness (20154) each hold a dummy aura as their third effect, whose base
    // points are the judgement: 31804 and 20187.
    CHECK_EQ(Paladin::JudgementOfSeal(SPELL_EFFECT_APPLY_AURA, SPELL_AURA_DUMMY, int32(JUDGEMENT_OF_TRUTH)),
             JUDGEMENT_OF_TRUTH);
    CHECK_EQ(Paladin::JudgementOfSeal(SPELL_EFFECT_APPLY_AURA, SPELL_AURA_DUMMY, int32(JUDGEMENT_OF_RIGHTEOUSNESS)),
             JUDGEMENT_OF_RIGHTEOUSNESS);

    // Seal of Justice (20164) and Seal of Insight (20165) have no third effect: 54158.
    CHECK_EQ(Paladin::JudgementOfSeal(0, 0, 0), SEAL_JUDGEMENT);

    // An effect that is no dummy aura names nothing, whatever its points: another aura, a dummy effect, a trigger
    // effect; and a dummy aura holding no spell id (0 or below) names none either.
    CHECK_EQ(Paladin::JudgementOfSeal(SPELL_EFFECT_APPLY_AURA, SPELL_AURA_PROC_TRIGGER_SPELL,
                                      int32(JUDGEMENT_OF_TRUTH)), SEAL_JUDGEMENT);
    CHECK_EQ(Paladin::JudgementOfSeal(SPELL_EFFECT_DUMMY, SPELL_AURA_DUMMY, int32(JUDGEMENT_OF_TRUTH)), SEAL_JUDGEMENT);
    CHECK_EQ(Paladin::JudgementOfSeal(SPELL_EFFECT_TRIGGER_SPELL, 0, int32(JUDGEMENT_OF_RIGHTEOUSNESS)),
             SEAL_JUDGEMENT);
    CHECK_EQ(Paladin::JudgementOfSeal(SPELL_EFFECT_APPLY_AURA, SPELL_AURA_DUMMY, 0), SEAL_JUDGEMENT);
    CHECK_EQ(Paladin::JudgementOfSeal(SPELL_EFFECT_APPLY_AURA, SPELL_AURA_DUMMY, -1), SEAL_JUDGEMENT);
}

TEST(PaladinJudgement_JudgementOfTruthDealsTwentyPercentMoreForEachStackOfCensure)
{
    // 31804's text: "increased by 20% for each application of Censure on the target": 100 percent plus 20 for each of
    // the five stacks Censure holds at most.
    CHECK_EQ(Paladin::JudgementOfTruthBonus(0), 1.0f);
    CHECK_EQ(Paladin::JudgementOfTruthBonus(1), 1.2f);
    CHECK_EQ(Paladin::JudgementOfTruthBonus(2), 1.4f);
    CHECK_EQ(Paladin::JudgementOfTruthBonus(3), 1.6f);
    CHECK_EQ(Paladin::JudgementOfTruthBonus(4), 1.8f);
    CHECK_EQ(Paladin::JudgementOfTruthBonus(5), 2.0f);
}

TEST(PaladinJudgement_TheRowsAnswerWhatTheyReadBeforeAnyCastAndNothingElse)
{
    SpellHandlerRegistry registry;
    Paladin::RegisterJudgement(registry);
    BareCreature caster;
    caster.Be(50249, 2);
    BareCreature victim;
    victim.Be(50249, 3);
    SpellRowStorage judgementStorage;
    SpellEntry const& judgement = SpellRow(judgementStorage, JUDGEMENT);

    // Judgement's one effect is the first; another effect index goes on to the engine's own handling.
    int32 value = 0;
    int32 word = 0;
    {
        DummyEffectContext other(caster, &victim, NULL, NULL, judgement, EFFECT_INDEX_1, value, ObjectGuid(), &victim,
                                 word);
        CHECK(registry.Dispatch<DummyEffectHook>(JUDGEMENT, other).IsContinue());
    }

    // The first effect ends the effect: with no target, and with a caster that holds no seal (nothing is cast).
    {
        DummyEffectContext noTarget(caster, NULL, NULL, NULL, judgement, EFFECT_INDEX_0, value, ObjectGuid(), NULL,
                                    word);
        CHECK(registry.Dispatch<DummyEffectHook>(JUDGEMENT, noTarget).IsReturn());
        DummyEffectContext noSeal(caster, &victim, NULL, NULL, judgement, EFFECT_INDEX_0, value, ObjectGuid(), &victim,
                                  word);
        CHECK(registry.Dispatch<DummyEffectHook>(JUDGEMENT, noSeal).IsReturn());
    }

    // Judgement of Truth's hit on a victim that holds no Censure of the caster keeps its multiplier and goes on.
    SpellRowStorage truthStorage;
    SpellEntry const& truth = SpellRow(truthStorage, JUDGEMENT_OF_TRUTH);
    float mod = 1.5f;
    DamageDoneContext done(caster, victim, truth, SPELL_DIRECT_DAMAGE, mod);
    CHECK(registry.Dispatch<DamageDoneHook>(JUDGEMENT_OF_TRUTH, done).IsContinue());
    CHECK_EQ(mod, 1.5f);
}

TEST(PaladinJudgement_TheEighteenSpellsOfTheOldFamilyExceptionStartProcsWhenAnAuraOrAnItemCastsThem)
{
    // The spells of the paladin family the old exception's mask matched (the 4.3.4 client data), each by its id: the
    // Judgements (20187, 20271, 31804, 32778, 41461, 41467, 53733, 54158, 57774, 85064), Holy Shock with its
    // damage and heal (20473, 25912, 25914) and the creatures' (32771, 36340, 38921), Consecration's tick (81297) and
    // the set bonus 26135.
    const uint32 MOVED[] = { 20187, 20271, 20473, 25912, 25914, 26135, 31804, 32771, 32778, 36340,
                             38921, 41461, 41467, 53733, 54158, 57774, 81297, 85064 };
    for (uint32 spellId : MOVED)
    {
        CHECK(Spells::TriggeredOrItemCastStartsProcs(spellId));
    }
    CHECK_EQ(sizeof(MOVED) / sizeof(uint32), std::size_t(18));

    // What the seals and the attacks cast was never in the mask, and stays out: Censure, the extra hit, the strikes of
    // Justice and Righteousness, Insight's proc, Crusader Strike, Templar's Verdict, Hammer of Wrath, Exorcism, Holy
    // Wrath, Consecration itself, Holy Light, the slow of Judgements of the Just (68055, which its talent casts and
    // which starts no procs) and an id none holds.
    for (uint32 spellId : { CENSURE, SEAL_OF_TRUTH_HIT, SEAL_OF_JUSTICE_STRIKE, SEAL_OF_RIGHTEOUSNESS_STRIKE,
                            SEAL_OF_INSIGHT_PROC, CRUSADER_STRIKE, 85256u, 24275u, 879u, HOLY_WRATH, 26573u, 635u,
                            68055u, 0u })
    {
        CHECK(!Spells::TriggeredOrItemCastStartsProcs(spellId));
    }
}
