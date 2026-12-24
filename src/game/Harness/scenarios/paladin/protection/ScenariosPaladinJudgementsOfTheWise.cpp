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

#include "Harness/scenarios/paladin/PaladinScenarioHelpers.h"

#include <map>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosPaladinJudgementsOfTheWise.cpp
 * @brief The scenario of the Protection talent Judgements of the Wise (2177): the mana a Judgement gives for every
 * Judgement used, one that missed too, and the Replenishment it no longer gives his party.
 */

namespace Harness
{
    using namespace PaladinScenarios;

    namespace
    {
        /// The fingerprints of what scenario 2177 casts, learns or puts on him beyond the base prints: Judgement
        /// (20271) and the judgements it casts (Judgement of Truth 31804, 54158 for the seals that name none),
        /// Judgements of the Wise (31878) and the mana it gives (31930), Replenishment (57669), which it no longer
        /// gives, Judgements of the Bold (89901) and its mana (89906), which stays behind a Judgement that landed, and
        /// the ranks of ProtPath with the Protection mastery, as prints.py writes them from the client data.
        std::vector<SpellPrint> const& JudgementsOfTheWisePrints()
        {
            static std::vector<SpellPrint> const prints = PaladinPrints(
            {
// 20271: 26 fields, fnv cea984e9
{ 20271, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectBasePoints", 2 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 31804: 26 fields, fnv f546586c
{ 31804, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1046764061 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 54158: 26 fields, fnv 78e37b50
{ 54158, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1048576000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 31878: 72 fields, fnv 5f518357
{ 31878, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 60 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", -1500 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 11 }, { "eff1.EffectSpellClassMask.Flags", 1266637395197952 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 55 }, { "eff2.EffectBasePoints", 8 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 31930: 26 fields, fnv 7393bf11
{ 31930, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 24 }, { "eff0.EffectAuraPeriod", 1000 }, { "eff0.EffectBasePoints", 30 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 57669: 26 fields, fnv b2f8c526
{ 57669, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 24 }, { "eff0.EffectAuraPeriod", 1000 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 12 }, { "eff0.ImplicitTarget_0", 56 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 89901: 26 fields, fnv 54f2d9cc
{ 89901, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 25 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 89906: 26 fields, fnv 72e26b0b
{ 89906, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 24 }, { "eff0.EffectAuraPeriod", 1000 }, { "eff0.EffectBasePoints", 25 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 63648: 49 fields, fnv 7ada8d89
{ 63648, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 118 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 136 }, { "eff1.EffectBasePoints", 6 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 127 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 20225: 49 fields, fnv 3cdfc4a1
{ 20225, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 12 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 2305851805306716160 }, { "eff0.EffectSpellClassMask.Flags2", 65536 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectBasePoints", 12 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 22 }, { "eff1.EffectSpellClassMask.Flags", 8796093022208 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 87164: 26 fields, fnv 8f28e88d
{ 87164, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 30 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 20145: 26 fields, fnv d35965c6
{ 20145, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 142 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 20488: 26 fields, fnv 6868a292
{ 20488, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", -20000 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 11 }, { "eff0.EffectSpellClassMask.Flags", 2048 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 53595: 72 fields, fnv 075416f2
{ 53595, { { "eff0.present", 1 }, { "eff0.Effect", 31 }, { "eff0.EffectBasePoints", 30 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_1", 13 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 30 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 9 }, { "eff1.EffectRadiusIndex_1", 13 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 64 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectTriggerSpell", 88263 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 84629: 72 fields, fnv 97dcd7e4
{ 84629, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 87 }, { "eff0.EffectBasePoints", -10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 42 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectTriggerSpell", 84627 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 187 }, { "eff2.EffectBasePoints", -6 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 84636: 49 fields, fnv 5d6d6f11
{ 84636, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 100 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 140737496743936 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", 30 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 7 }, { "eff1.EffectSpellClassMask.Flags", 9007749010554880 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 84633: 49 fields, fnv afa0ef24
{ 84633, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 40 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 32 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectBasePoints", -80 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 14 }, { "eff1.EffectSpellClassMask.Flags", 32 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 53600: 72 fields, fnv bfe94a14
{ 53600, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectChainTargets", 1 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 100 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.EffectBasePoints", 100 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectIndex", 2 } } },
// 20925: 26 fields, fnv a8c1dd5d
{ 20925, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 150 }, { "eff0.EffectBasePoints", 20 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 85646: 26 fields, fnv a107c03e
{ 85646, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags2", 16384 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 70940: 26 fields, fnv f35ef77c
{ 70940, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAmplitude", 1065353216 }, { "eff0.EffectAura", 87 }, { "eff0.EffectBasePoints", -20 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.EffectRadiusIndex_0", 10 }, { "eff0.EffectSpellClassMask.Flags", 2048 }, { "eff0.ImplicitTarget_0", 56 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 76671: 49 fields, fnv 0a478e2f
{ 76671, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 51 }, { "eff0.EffectBonusCoefficient", 1074790400 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 2 }, { "eff0.EffectSpellClassMask.Flags", 33554432 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 225 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 86474: 26 fields, fnv d7de8265
{ 86474, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 318 }, { "eff0.EffectBasePoints", 8 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 88263: 26 fields, fnv 68916fb6
{ 88263, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 30 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 14 }, { "eff0.EffectRadiusIndex_1", 14 }, { "eff0.ImplicitTarget_0", 53 }, { "eff0.ImplicitTarget_1", 16 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 84627: 26 fields, fnv ef2c783d
{ 84627, { { "eff0.present", 1 }, { "eff0.Effect", 137 }, { "eff0.EffectBasePoints", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            });
            return prints;
        }

        /**
         * S2177 `paladin-judgements-of-the-wise`: a level 85 human paladin who has learned the Protection path
         * (ProtPath: five points a tier, so that the tree names Protection his primary one and teaches Judgements of
         * the Wise, 31878), taught Judgement (20271), Seal of Truth on him (entered at step 0), Judgements of the Bold
         * (89901) put on him by an aura (the guard: that talent pays only for a Judgement that landed), and a Camel
         * three yards ahead. No gear (a Judgement takes his attack power and spell power, not a weapon). Two
         * Judgements, each cast at the Camel as the cast handler makes it, his Judgement made ready and his mana
         * full for the cast, his own attack stopped after it; each act reads what he holds right after its cast:
         *  - 0: a Judgement that lands (every roll made a plain hit, ArmSealRolls);
         *  - 1: the auras of the first one taken off (31930, 89906, 57669), then a Judgement whose hit roll is forced
         *    a miss (ArmStrike), proved by the Camel's damage log of Judgement of Truth in the step's windows, which
         *    the miss leaves empty; 2: the last read.
         *
         * `judgementsOfTheWise`: `hit=<31930 held after the landed Judgement>,miss=<31930 held after the missed
         * one>,replenish=<57669 held after the landed one>,bold=<89906 held after the landed one>/<after the missed
         * one>`. OK at `hit=1,miss=1,replenish=0,bold=1/0`: the talent gives its mana for a Judgement used, a missed
         * one too, and no Replenishment (Communion's); Judgements of the Bold gives its own mana only for the one that
         * landed. On world database 22.16.050 and the old code the talent paid nothing: its legacy dummy-proc row
         * answers only for a Judgement (category 1210), whose hit has no damage, and the talent has no proc row, so
         * neither the hit nor the cast end passes the hit-kind test (BUG): `hit=0,miss=0,replenish=0,bold=1/0`
         * (`replenish=0` reads the same on both trees). INVALID when the stage did not teach
         * 31878, Seal of Truth or 89901 did not hold, a Judgement was refused, the first did not deal its judgement or
         * the second dealt one.
         */
        class PaladinJudgementsOfTheWise : public PaladinSealScenario
        {
        public:
            PaladinJudgementsOfTheWise()
                : PaladinSealScenario("paladin-judgements-of-the-wise", 2177, "judgementsOfTheWise") {}

        protected:
            /// Judgement: his stage teaches it. The tree teaches Judgements of the Wise with its first talent.
            std::vector<uint32> KitSpells() const override { return { kJudgement }; }

            /// The path's ranks: the first is a tier-0 talent, which names Protection his primary tree.
            std::vector<std::pair<uint32, uint32> > Talents() const override { return PaladinTalents(ProtPath()); }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps;
                steps.push_back(Wait(kStepMs));
                steps.push_back(Wait(kStepMs));
                steps.push_back(Wait(kEndMs));
                return steps;
            }

            std::vector<SpellPrint> Prints() const override { return JudgementsOfTheWisePrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (atRead)
                {
                    // every roll of the act was made by its read: what is left armed is dropped
                    DropForced();
                    return;
                }
                if (!p || !camel || k == kEndStep)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (k == kLandedStep)
                {
                    reads["taught"] = Holds(p, kJudgementsOfTheWise);
                    reads["sealed"] = EnterSeal(*p, kSealOfTruth) ? 1 : 0;
                    p->CastSpell(p, kJudgementsOfTheBold, true);
                    reads["boldOn"] = Holds(p, kJudgementsOfTheBold);
                }
                else
                {
                    for (uint32 aura : { kWiseMana, kBoldMana, kReplenishment })
                    {
                        p->Auras().RemoveAurasDueToSpell(aura);
                    }
                }
                Judge(*p, *camel, k, k == kLandedStep, reads);
                m_rec.Note("step " + U(k + 1) + ": Judgement " + (k == kLandedStep ? "landed" : "forced to miss") +
                           ", the mana aura " + U(kWiseMana) + (reads["wise"] ? " is on him" : " is not on him"));
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " +
                           U(uint32(kSteps)) + ")";
                }
                if (Kept(st, kLandedStep, "taught") != 1 || Kept(st, kLandedStep, "sealed") != 1 ||
                    Kept(st, kLandedStep, "boldOn") != 1)
                {
                    return "INVALID(the stage did not teach Judgements of the Wise (" + U(kJudgementsOfTheWise) +
                           "), or Seal of Truth or Judgements of the Bold (" + U(kJudgementsOfTheBold) +
                           ") did not hold)";
                }
                for (uint32 k : { kLandedStep, kMissedStep })
                {
                    if (Kept(st, k, "cast") != 1)
                    {
                        return "INVALID(the spellbook refused the Judgement of step " + U(k + 1) + ")";
                    }
                }
                if (HitAmounts(kLandedStep, kTruthJudgement).empty())
                {
                    return "INVALID(the Judgement of step 1 dealt no Judgement of Truth)";
                }
                if (!HitAmounts(kMissedStep, kTruthJudgement).empty())
                {
                    return "INVALID(the Judgement of step 2 was meant to miss and dealt a Judgement of Truth)";
                }

                std::string const value = "hit=" + std::to_string(Kept(st, kLandedStep, "wise")) +
                                          ",miss=" + std::to_string(Kept(st, kMissedStep, "wise")) +
                                          ",replenish=" + std::to_string(Kept(st, kLandedStep, "replenish")) +
                                          ",bold=" + std::to_string(Kept(st, kLandedStep, "bold")) + "/" +
                                          std::to_string(Kept(st, kMissedStep, "bold"));
                bool const ok = Kept(st, kLandedStep, "wise") == 1 && Kept(st, kMissedStep, "wise") == 1 &&
                                Kept(st, kLandedStep, "replenish") == 0 && Kept(st, kLandedStep, "bold") == 1 &&
                                Kept(st, kMissedStep, "bold") == 0;
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "every Judgement used gives him the mana aura of Judgements of the Wise, one that missed too, "
                       "and no Replenishment; Judgements of the Bold pays only for the Judgement that landed)";
            }

        private:
            /// One Judgement at the Camel as the cast handler makes it: its health full, combat held, Judgement made
            /// ready and his mana full, every roll of the cast and of what it starts a plain hit (`lands`) or the hit
            /// roll of the cast a miss, his own attack stopped after it; what he holds afterwards is kept under
            /// `wise`, `replenish` and `bold`.
            void Judge(Player& p, Creature& camel, uint32 k, bool lands, std::map<std::string, int64>& reads)
            {
                camel.SetHealth(camel.GetMaxHealth());
                HoldInCombat(p, camel);
                ReadyCast(p, kJudgement);
                if (lands)
                {
                    ArmSealRolls(p);
                }
                else
                {
                    ArmStrike(p, Combat::ForcedOutcome::Miss);
                }
                reads["cast"] = CastAsHandler(&p, kJudgement, &camel, uint8(k + 1)) ? 1 : 0;
                p.Combat().AttackStop();
                reads["wise"] = Holds(&p, kWiseMana);
                reads["replenish"] = Holds(&p, kReplenishment);
                reads["bold"] = Holds(&p, kBoldMana);
            }

            /// Judgement of Truth, the judgement of Seal of Truth.
            static constexpr uint32 kTruthJudgement = 31804;
            /// Judgements of the Wise, the passive the tree teaches, and the mana aura it gives; Replenishment, which
            /// Communion's Judgement casts.
            static constexpr uint32 kJudgementsOfTheWise = 31878;
            static constexpr uint32 kWiseMana = 31930;
            static constexpr uint32 kReplenishment = 57669;
            /// Judgements of the Bold, put on him by an aura, and the mana aura it gives.
            static constexpr uint32 kJudgementsOfTheBold = 89901;
            static constexpr uint32 kBoldMana = 89906;
            /// The steps: the landed Judgement, the missed one, the end.
            static constexpr uint32 kStepMs = 2500;
            static constexpr uint32 kEndMs = 1000;
            static constexpr uint32 kLandedStep = 0;
            static constexpr uint32 kMissedStep = 1;
            static constexpr uint32 kEndStep = 2;
            static constexpr size_t kSteps = 3;
        };
    }

    void RegisterPaladinJudgementsOfTheWiseScenarios(Runner& r)
    {
        r.Register(new PaladinJudgementsOfTheWise());
    }
}
