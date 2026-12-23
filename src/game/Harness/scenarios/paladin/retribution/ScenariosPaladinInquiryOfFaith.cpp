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

#include <cstdlib>
#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosPaladinInquiryOfFaith.cpp
 * @brief The scenario of the Retribution talent Inquiry of Faith (2085): the 200 percent it adds to Inquisition's
 * duration at its third rank, a shorter Inquisition cast over a longer one, and the 30 percent it adds to Censure's
 * tick.
 */

namespace Harness
{
    using namespace PaladinScenarios;

    namespace
    {
        /// The fingerprints of what scenario 2085 casts or puts on him beyond the base prints: Inquisition (84963) and
        /// the three ranks of Inquiry of Faith (53380, 53381, 53382), as prints.py writes them from the client data.
        std::vector<SpellPrint> const& InquiryOfFaithPrints()
        {
            static std::vector<SpellPrint> const prints = PaladinPrints(
            {
// 84963: 26 fields, fnv 7eb9b96a
{ 84963, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", 30 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 2 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 53380: 49 fields, fnv 8627bdfe
{ 53380, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 22 }, { "eff0.EffectSpellClassMask.Flags", 536870912 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectBasePoints", 66 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 1 }, { "eff1.EffectSpellClassMask.Flags2", 32768 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 53381: 49 fields, fnv 946da860
{ 53381, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 20 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 22 }, { "eff0.EffectSpellClassMask.Flags", 536870912 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectBasePoints", 133 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 1 }, { "eff1.EffectSpellClassMask.Flags2", 32768 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 53382: 49 fields, fnv 00f179b4
{ 53382, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 30 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 22 }, { "eff0.EffectSpellClassMask.Flags", 536870912 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectBasePoints", 200 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 1 }, { "eff1.EffectSpellClassMask.Flags2", 32768 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
            });
            return prints;
        }

        /**
         * S2085 `paladin-inquiry-of-faith`: a level 85 human paladin with no talents who holds Inquiry of Faith's third
         * rank (53382: +30 percent on Censure's periodic damage, +200 percent on Inquisition's duration) as a deep
         * talent is staged, by call with him as the caster, taught Inquisition (84963), Seal of Truth on him, a
         * two-hander (3.6 s) in his hands and a Camel three yards ahead. Seven steps, each acting at its start; the
         * three casts are made as the cast handler makes it (CastAsHandler: his cooldown, the category's and the
         * global cooldown off first, his mana full) with his Holy Power set, and his holder of Inquisition read in the
         * act:
         *  - 1: Holy Power 1: the holder lasts 4 s for the Holy Power, 200 percent longer: 12000 ms;
         *  - 2: Holy Power 3: 36000 ms, over the 12000 ms holder of step 1;
         *  - 3: Holy Power 1 over the 36000 ms holder: 12000 ms (the recast replaces the longer holder, web R7);
         *  - 4 and 5: Inquisition taken off him, one white swing at the Camel forced to a plain hit (Seal of Truth's
         *    Censure and extra hit made certain too), the Camel's Censure off first, with the rank at step 4 and taken
         *    off him at step 5: the first tick of Censure (at one stack, 3 s after the swing) of each, the steps
         *    lasting 3.5 s so that the tick falls in the step's windows;
         *  - 0: his stage (500 ms); 6: nothing (the last read).
         *
         * `inquiryOfFaith`: `rank=<its first effect's amount>,inq=<the duration at 1 Holy Power>/<at 3>/<the recast at
         * 1>,censure=<whether the tick with the rank is 130 percent of the tick without it, within the whole
         * numbers>`. OK at `rank=30,inq=12000/36000/12000,censure=yes` (one line) on both trees: the talent's two
         * spell modifiers (duration and periodic damage) are the engine's. INVALID when the stage did not hold the
         * rank, Seal of Truth or the two-hander, no tick of Censure was logged in a swing step's windows, or a
         * cast was refused (no holder after it).
         */
        class PaladinInquiryOfFaith : public PaladinSealScenario
        {
        public:
            PaladinInquiryOfFaith() : PaladinSealScenario("paladin-inquiry-of-faith", 2085, "inquiryOfFaith") {}

        protected:
            /// Inquisition: his stage teaches it.
            std::vector<uint32> KitSpells() const override { return { kInquisition }; }

            void AfterStage(Player& p) override
            {
                m_hands = GiveTwoHander(p) != NULL;
                m_rec.Note(std::string("his two-hander: ") + (m_hands ? "equipped" : "not equipped"));
            }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps;
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    steps.push_back(Wait(kStepMs[k]));
                }
                return steps;
            }

            std::vector<SpellPrint> Prints() const override { return InquiryOfFaithPrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (atRead || !p || !camel)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                switch (k)
                {
                    case kSetupStep:
                        SealsOff(*p);
                        reads["seal"] = EnterSeal(*p, kSealOfTruth) ? 1 : 0;
                        PutAura(p, kRankThree, p);
                        reads["rank"] = Holds(p, kRankThree);
                        reads["amount"] = int64(FirstAmount(*p, kRankThree));
                        camel->Auras().RemoveAurasDueToSpell(kCensure);
                        reads["held"] = int64(HoldWeaponDamage(*p));
                        m_rec.Note("his seal and his rank of Inquiry of Faith: " +
                                   std::string(Word(reads["seal"] != 0)) + ", " + Word(reads["rank"] != 0));
                        break;
                    case kShortStep:
                    case kLongStep:
                    case kRecastStep:
                        Inquisition(*p, *camel, k, k == kLongStep ? kMaxHolyPower : 1, reads);
                        break;
                    case kRankSwingStep:
                    case kPlainSwingStep:
                        p->Auras().RemoveAurasDueToSpell(kInquisition);
                        if (k == kPlainSwingStep)
                        {
                            p->Auras().RemoveAurasDueToSpell(kRankThree);
                        }
                        reads["rank"] = Holds(p, kRankThree);
                        camel->SetHealth(camel->GetMaxHealth());
                        camel->Auras().RemoveAurasDueToSpell(kCensure);
                        HoldWeaponDamage(*p);
                        WhiteHit(*p, *camel);
                        m_rec.Note("swing at step " + U(k + 1) + ": the rank " +
                                   (reads["rank"] ? "stands on him" : "is off him") + ", Censure " +
                                   U(StacksOf(*p, *camel, kCensure)) + " stack(s) after it");
                        break;
                    default:
                        break;
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " +
                           U(uint32(kSteps)) + ")";
                }
                if (!m_hands || Kept(st, kSetupStep, "seal") != 1 || Kept(st, kSetupStep, "rank") != 1)
                {
                    return "INVALID(his two-hander, Seal of Truth or the rank of Inquiry of Faith did not hold; the "
                           "notes name which)";
                }
                for (uint32 k : { kShortStep, kLongStep, kRecastStep })
                {
                    if (Kept(st, k, "dur") < 0)
                    {
                        return "INVALID(Inquisition left no holder at step " + U(k + 1) + ")";
                    }
                }
                int64 const withRank = FirstTick(kRankSwingStep);
                int64 const without = FirstTick(kPlainSwingStep);
                if (withRank == 0 || without == 0 || Kept(st, kRankSwingStep, "rank") != 1 ||
                    Kept(st, kPlainSwingStep, "rank") != 0)
                {
                    return "INVALID(no tick of Censure was logged in the windows of step " + U(kRankSwingStep + 1) +
                           " or " + U(kPlainSwingStep + 1) + ", or the rank was not on him and off him as the steps "
                           "need)";
                }
                // 130 percent of the tick without the rank, to the whole numbers each tick is cut to (a tick of 38
                // is 49.4)
                bool const plus30 = std::llabs(10 * withRank - 13 * without) <= 30;
                std::string const value = "rank=" + std::to_string(Kept(st, kSetupStep, "amount")) + ",inq=" +
                                          std::to_string(Kept(st, kShortStep, "dur")) + "/" +
                                          std::to_string(Kept(st, kLongStep, "dur")) + "/" +
                                          std::to_string(Kept(st, kRecastStep, "dur")) + ",censure=" +
                                          Word(plus30);
                bool const ok = Kept(st, kSetupStep, "amount") == kPercentOfTick &&
                                Kept(st, kShortStep, "dur") == 12000 && Kept(st, kLongStep, "dur") == 36000 &&
                                Kept(st, kRecastStep, "dur") == 12000 && Kept(st, kRecastStep, "was") == 36000 &&
                                plus30;
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "Inquisition lasts 4 s for each Holy Power it counts and Inquiry of Faith rank 3 adds 200 "
                       "percent to that (12000 ms at 1 Holy Power, 36000 at 3), a cast at 1 over the 36000 ms holder "
                       "(which stood at " + std::to_string(Kept(st, kRecastStep, "was")) + " ms) leaves 12000; the "
                       "rank adds 30 percent to Censure's tick (" + std::to_string(withRank) + " with it, " +
                       std::to_string(without) + " without))";
            }

        private:
            /// The first tick of Censure in the windows of step `k`: 0 when none came.
            int64 FirstTick(uint32 k) const
            {
                std::vector<uint32> const ticks = TickAmounts(k, kCensure);
                return ticks.empty() ? 0 : int64(ticks[0]);
            }

            /// Inquisition cast at himself at step k with his Holy Power at `holyPower` as the cast handler makes it:
            /// the Camel held in combat with him so that the Holy Power does not fade, the holder before the cast noted
            /// (`was`), the duration of the holder after it read (`dur`, -1 for none).
            void Inquisition(Player& p, Creature& camel, uint32 k, uint32 holyPower,
                             std::map<std::string, int64>& reads)
            {
                HoldInCombat(p, camel);
                SpellAuraHolder const* before = p.Auras().GetSpellAuraHolder(kInquisition);
                reads["was"] = before ? int64(before->GetAuraMaxDuration()) : -1;
                ReadyCast(p, kInquisition);
                reads["before"] = int64(SetHolyPower(p, holyPower));
                reads["cast"] = CastAsHandler(&p, kInquisition, &p, uint8(k + 1)) ? 1 : 0;
                p.Combat().AttackStop();
                SpellAuraHolder const* holder = p.Auras().GetSpellAuraHolder(kInquisition);
                reads["dur"] = holder ? int64(holder->GetAuraMaxDuration()) : -1;
                m_rec.Note("step " + U(k + 1) + ": Inquisition at Holy Power " + U(uint32(reads["before"])) + ", the "
                           "holder lasts " + std::to_string(reads["dur"]) + " ms");
            }

            static constexpr uint32 kInquisition = 84963;
            static constexpr uint32 kRankThree = 53382;
            /// The amount of 53382's first effect: the percent it adds to Censure's tick.
            static constexpr int64 kPercentOfTick = 30;
            /// The setup, the three casts, the two swings (3.5 s each, so that the tick 3 s after a swing falls in its
            /// windows) and the last read.
            static constexpr size_t kSteps = 7;
            static constexpr uint32 kStepMs[kSteps] = { 500, 2500, 2500, 2500, 3500, 3500, 500 };
            static constexpr uint32 kSetupStep = 0;
            static constexpr uint32 kShortStep = 1;
            static constexpr uint32 kLongStep = 2;
            static constexpr uint32 kRecastStep = 3;
            static constexpr uint32 kRankSwingStep = 4;
            static constexpr uint32 kPlainSwingStep = 5;

            bool m_hands = false;
        };
    }

    void RegisterPaladinInquiryOfFaithScenarios(Runner& r)
    {
        r.Register(new PaladinInquiryOfFaith());
    }
}
