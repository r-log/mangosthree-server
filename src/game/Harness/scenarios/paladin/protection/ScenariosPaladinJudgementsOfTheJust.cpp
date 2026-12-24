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

#include <cmath>
#include <map>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosPaladinJudgementsOfTheJust.cpp
 * @brief The scenario of the Protection talent Judgements of the Just (2178): the slow it casts once for a Judgement
 * that landed, none for one that missed, and none more for the judgement of a seal.
 */

namespace Harness
{
    using namespace PaladinScenarios;

    namespace
    {
        /// The fingerprints of what scenario 2178 casts, learns or puts on him beyond the base prints: Judgement
        /// (20271) and the judgements it casts (Judgement of Truth 31804, of Righteousness 20187), Judgements of the
        /// Just rank 2 (53696) and the slow it casts (68055), and the ranks of ProtPath with the Protection mastery,
        /// as prints.py writes them from the client data.
        std::vector<SpellPrint> const& JudgementsOfTheJustPrints()
        {
            static std::vector<SpellPrint> const prints = PaladinPrints(
            {
// 20271: 26 fields, fnv cea984e9
{ 20271, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectBasePoints", 2 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 31804: 26 fields, fnv f546586c
{ 31804, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1046764061 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 20187: 49 fields, fnv 9cdb474d
{ 20187, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1050924810 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 1 }, { "eff2.Effect", 3 }, { "eff2.EffectBasePoints", 108 }, { "eff2.EffectBonusCoefficient", 1030590824 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectRealPointsPerLevel", 1099956224 }, { "eff2.EffectIndex", 2 } } },
// 53696: 49 fields, fnv e26d2617
{ 53696, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", -20 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 3 }, { "eff0.EffectSpellClassMask.Flags2", 64 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 107 }, { "eff2.EffectBasePoints", 1000 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 1 }, { "eff2.EffectSpellClassMask.Flags", 512 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 68055: 26 fields, fnv a6c35c45
{ 68055, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 342 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 8 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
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
         * S2178 `paladin-judgements-of-the-just`: a level 85 human paladin who has learned the Protection path
         * (ProtPath: five points a tier) and Judgements of the Just rank 2 (53696: the slow is 20 percent), taught
         * Judgement (20271), and a Camel three yards ahead. No gear. Three Judgements, each cast at the Camel as the
         * cast handler makes it, his Judgement made ready and his mana full for the cast, the Camel's slow (68055)
         * taken off before it and its attack time read before and after, his own attack stopped after it; the casts of
         * 68055 he made are counted from the packets of the act (one SMSG_SPELL_GO each):
         *  - 0: Seal of Truth on him (entered at the act), a Judgement that lands (every roll made a plain hit,
         *    ArmSealRolls), its judgement 31804; the casts of 68055 and the Camel's attack time as a percent more than
         *    before;
         *  - 1: the same Judgement with its hit roll forced a miss (ArmStrike), no judgement dealt;
         *  - 2: Seal of Righteousness in the place of the seal, a Judgement that lands, its judgement 20187; the casts
         *    of 68055 again.
         * The Camel's attack time reads 20 percent more with the slow on it (the engine's
         * Unit::ApplyAttackTimePercentMod at -20 multiplies it by 1.2: 2000 to 2400).
         *
         * `judgementsOfTheJust`: `casts=<the casts of 68055 for the landed Judgement>,slow=<the percent more the
         * Camel's attack time reads with it>,miss=<the casts for the missed one>,righteous=<the casts for the landed
         * Judgement under Seal of Righteousness>`. OK at `casts=1,slow=20,miss=0,righteous=1`: the talent casts the
         * slow once for the Judgement, and the talent's own modifier on it gives the 20 percent; the Judgement that
         * missed casts none; and under Seal of Righteousness the Judgement casts it once as well. On world database
         * 22.16.050 and the old code the talent's proc cast it again for the judgement the seal cast (BUG):
         * `casts=2,slow=20,miss=0,righteous=2`. INVALID when the stage did not teach
         * 53696, a Judgement was refused, a Judgement that should land dealt no judgement, or the one forced to miss
         * dealt one.
         */
        class PaladinJudgementsOfTheJust : public PaladinSealScenario
        {
        public:
            PaladinJudgementsOfTheJust()
                : PaladinSealScenario("paladin-judgements-of-the-just", 2178, "judgementsOfTheJust") {}

        protected:
            /// Judgement: his stage teaches it.
            std::vector<uint32> KitSpells() const override { return { kJudgement }; }

            /// The path's ranks and then the talent's second rank (tier 1: five points in the tree before it).
            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return PaladinTalents(Appended(ProtPath(), { kJudgementsOfTheJust }));
            }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps;
                steps.push_back(Wait(kStepMs));
                steps.push_back(Wait(kStepMs));
                steps.push_back(Wait(kStepMs));
                steps.push_back(Wait(kEndMs));
                return steps;
            }

            std::vector<SpellPrint> Prints() const override { return JudgementsOfTheJustPrints(); }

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
                    reads["taught"] = Holds(p, kJudgementsOfTheJust);
                    SealsOff(*p);
                    reads["sealed"] = EnterSeal(*p, kSealOfTruth) ? 1 : 0;
                }
                else if (k == kRighteousStep)
                {
                    SealsOff(*p);
                    reads["sealed"] = EnterSeal(*p, kSealOfRighteousness) ? 1 : 0;
                }
                Judge(*p, *camel, k, k != kMissedStep, reads);
                m_rec.Note("step " + U(k + 1) + ": " + U(uint32(reads["casts"])) + " casts of " + U(kSlow) +
                           ", the Camel's attack time " + U(uint32(reads["before"])) + " ms before and " +
                           U(uint32(reads["after"])) + " ms after");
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
                    Kept(st, kRighteousStep, "sealed") != 1)
                {
                    return "INVALID(the stage did not teach Judgements of the Just (" + U(kJudgementsOfTheJust) +
                           "), or a seal did not hold)";
                }
                for (uint32 k : { kLandedStep, kMissedStep, kRighteousStep })
                {
                    if (Kept(st, k, "cast") != 1)
                    {
                        return "INVALID(the spellbook refused the Judgement of step " + U(k + 1) + ")";
                    }
                    if (Kept(st, k, "before") <= 0)
                    {
                        return "INVALID(the Camel's attack time did not read at step " + U(k + 1) + ")";
                    }
                }
                if (HitAmounts(kLandedStep, kTruthJudgement).empty() ||
                    HitAmounts(kRighteousStep, kRighteousJudgement).empty())
                {
                    return "INVALID(a Judgement that should land dealt no judgement of its seal)";
                }
                if (!HitAmounts(kMissedStep, kTruthJudgement).empty())
                {
                    return "INVALID(the Judgement of step 2 was meant to miss and dealt a Judgement of Truth)";
                }

                int64 const casts = Kept(st, kLandedStep, "casts");
                int64 const slow = Kept(st, kLandedStep, "slow");
                int64 const miss = Kept(st, kMissedStep, "casts");
                int64 const righteous = Kept(st, kRighteousStep, "casts");
                std::string const value = "casts=" + std::to_string(casts) + ",slow=" + std::to_string(slow) +
                                          ",miss=" + std::to_string(miss) + ",righteous=" + std::to_string(righteous);
                bool const ok = casts == 1 && slow == 20 && miss == 0 && righteous == 1;
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "a Judgement that landed casts the slow once, 20 percent at rank 2 from the talent's own "
                       "modifier on it, one that missed casts none, and with Seal of Righteousness on him (its "
                       "judgement is 20187) the Judgement casts it once as well: " + std::to_string(righteous) +
                       " cast)";
            }

        private:
            /// One Judgement at the Camel as the cast handler makes it: its health full, its slow off, combat held,
            /// Judgement made ready and his mana full, every roll of the cast and of what it starts a plain hit
            /// (`lands`) or the hit roll of the cast a miss, his own attack stopped after it; kept under `casts` (the
            /// casts of 68055 he made in the act), `before` and `after` (the Camel's attack time in ms) and `slow` (the
            /// percent more it reads after).
            void Judge(Player& p, Creature& camel, uint32 k, bool lands, std::map<std::string, int64>& reads)
            {
                camel.SetHealth(camel.GetMaxHealth());
                camel.Auras().RemoveAurasDueToSpell(kSlow);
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
                int64 const before = int64(camel.GetAttackTime(BASE_ATTACK));
                size_t const from = m_rec.Packets().size();
                reads["cast"] = CastAsHandler(&p, kJudgement, &camel, uint8(k + 1)) ? 1 : 0;
                p.Combat().AttackStop();
                int64 const after = int64(camel.GetAttackTime(BASE_ATTACK));
                reads["casts"] = int64(CastsSince(m_rec, from, p, kSlow));
                reads["before"] = before;
                reads["after"] = after;
                reads["slow"] = before > 0 ? int64(std::lround(100.0 * double(after) / double(before))) - 100 : -100;
            }

            /// Judgement of Truth and of Righteousness, the judgements of the seals.
            static constexpr uint32 kTruthJudgement = 31804;
            static constexpr uint32 kRighteousJudgement = 20187;
            /// Judgements of the Just rank 2, the passive, and the slow it casts.
            static constexpr uint32 kJudgementsOfTheJust = 53696;
            static constexpr uint32 kSlow = 68055;
            /// The steps: the landed Judgement, the missed one, the one under Seal of Righteousness, the end.
            static constexpr uint32 kStepMs = 2500;
            static constexpr uint32 kEndMs = 1000;
            static constexpr uint32 kLandedStep = 0;
            static constexpr uint32 kMissedStep = 1;
            static constexpr uint32 kRighteousStep = 2;
            static constexpr uint32 kEndStep = 3;
            static constexpr size_t kSteps = 4;
        };
    }

    void RegisterPaladinJudgementsOfTheJustScenarios(Runner& r)
    {
        r.Register(new PaladinJudgementsOfTheJust());
    }
}
