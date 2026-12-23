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
 * @file ScenariosPaladinLongArmOfTheLaw.cpp
 * @brief The scenario of the Retribution talent Long Arm of the Law (2070): the speed a Judgement gives at a target
 * 15 yards or more away, none at ten, and the range Improved Judgement gives the Judgement.
 */

namespace Harness
{
    using namespace PaladinScenarios;

    namespace
    {
        /// The fingerprints of what scenario 2070 casts, learns or puts on him beyond the base prints: Judgement
        /// (20271) and the judgements it casts (Judgement of Truth 31804; 54158 for the seals that name none), the
        /// Retribution tree's primary spells and mastery (Templar's Verdict 85256, Sheath of Light 53503, Two-Handed
        /// Weapon Specialization 20113, Judgements of the Bold 89901 and the mana it gives 89906, Hand of Light 76672
        /// and its hit 96172), the ranks of RetPath (Crusade 31868 and its trigger 94686, Improved Judgement 87175,
        /// Guardian's Favor 20175, Rule of Law 87461), Improved Judgement's first rank (87174) and Long Arm of the Law
        /// (87168, 87172) with the speed it gives (87173), as prints.py writes them from the client data.
        std::vector<SpellPrint> const& LongArmPrints()
        {
            static std::vector<SpellPrint> const prints = PaladinPrints(
            {
// 20271: 26 fields, fnv cea984e9
{ 20271, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectBasePoints", 2 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 31804: 26 fields, fnv f546586c
{ 31804, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1046764061 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 54158: 26 fields, fnv 78e37b50
{ 54158, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1048576000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 89901: 26 fields, fnv 54f2d9cc
{ 89901, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 25 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 89906: 26 fields, fnv 72e26b0b
{ 89906, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 24 }, { "eff0.EffectAuraPeriod", 1000 }, { "eff0.EffectBasePoints", 25 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 85256: 26 fields, fnv a7931d17
{ 85256, { { "eff0.present", 1 }, { "eff0.Effect", 31 }, { "eff0.EffectBasePoints", 30 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 53503: 72 fields, fnv eb4c5ec7
{ 53503, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 237 }, { "eff0.EffectBasePoints", 30 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 126 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 238 }, { "eff1.EffectBasePoints", 30 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 127 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 55 }, { "eff2.EffectBasePoints", 8 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 20113: 26 fields, fnv 4beee85b
{ 20113, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", 25 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 76672: 49 fields, fnv 553e62a0
{ 76672, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBonusCoefficient", 1074161254 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 2 }, { "eff0.EffectSpellClassMask.Flags", 33554432 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 210 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 96172: 26 fields, fnv 35fff313
{ 96172, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectAmplitude", 1065353216 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 31868: 72 fields, fnv dc3f4837
{ 31868, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 15 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 1548112374005760 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectBasePoints", 30 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 1548112374005760 }, { "eff1.EffectSpellClassMask.Flags2", 532480 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 231 }, { "eff2.EffectBasePoints", 300 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectTriggerSpell", 94686 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 94686: 26 fields, fnv 14bec0ba
{ 94686, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 2147483648 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 87175: 26 fields, fnv d89d18bb
{ 87175, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 20 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 5 }, { "eff0.EffectSpellClassMask.Flags", 8388608 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 20175: 49 fields, fnv 84097c7e
{ 20175, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", -120000 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 11 }, { "eff0.EffectSpellClassMask.Flags", 128 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", 4000 }, { "eff1.EffectBonusCoefficient", 1065353216 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 1 }, { "eff1.EffectSpellClassMask.Flags", 16 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 87461: 26 fields, fnv fe60eb15
{ 87461, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 15 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 7 }, { "eff0.EffectSpellClassMask.Flags", 1266637395197952 }, { "eff0.EffectSpellClassMask.Flags2", 540672 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 87174: 26 fields, fnv 371e2cae
{ 87174, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 5 }, { "eff0.EffectSpellClassMask.Flags", 8388608 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 87168: 26 fields, fnv 0e5732c7
{ 87168, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 17179869184 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 87172: 26 fields, fnv ee62d2ee
{ 87172, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 5 }, { "eff0.EffectSpellClassMask.Flags", 8388608 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 87173: 26 fields, fnv d9b68d6a
{ 87173, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 31 }, { "eff0.EffectBasePoints", 45 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 17582522880 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            });
            return prints;
        }

        /**
         * S2070 `paladin-long-arm-of-the-law`: a level 85 human paladin who has learned the Retribution path (RetPath,
         * which holds Improved Judgement rank 2: Judgement's range 10 yards and 20 more) and Long Arm of the Law rank 2
         * (87172: a 100 percent chance), taught Judgement (20271), Seal of Truth on him and a Camel. Five steps 2.5 s
         * apart, each acting at its start: the speed taken off him, the Camel moved by call to the step's yards ahead
         * of him on his line (CamelAt; the distance between their centres read), its health full, combat held,
         * Judgement made ready and his mana full, every roll of the cast and of what it starts a plain hit, and
         * Judgement cast at it as the cast handler makes it; his run speed read before and right after the cast:
         *  - 0: the Camel 20 yards away: the judgement is dealt and 87173 stands on him, 4000 ms, his run speed 45
         *    percent up (87173's effect: aura 31, 45 percent, 4 s);
         *  - 1: 10 yards: the judgement is dealt and he has no 87173;
         *  - 2: 25 yards, past Judgement's own 10 and within the 30 Improved Judgement gives: the judgement is dealt
         *    and 87173 stands on him, as at 20;
         *  - 3: 40 yards, past the 30 and the few yards a start check allows: the cast is refused for range and he
         *    has no 87173;
         *  - 4: the last read.
         * The talent's text is "a Judgement used on targets at or further than 15 yards from you" and the distance is
         * the one between the centres (87168, 87172).
         *
         * `longArm`: `d20=<the speed at 20 yards>,d10=<at 10>,d25=<at 25>,d40=<at 40>`, each `87173:+<the percent>:<the
         * ms the holder has>` when 87173 stands on him after a judgement dealt, `none` when a judgement was dealt and
         * it does not, else the refusal the cast met (`out-of-range`). OK at
         * `d20=87173:+45:4000,d10=none,d25=87173:+45:4000,d40=out-of-range`: a Judgement at 15 yards or more gives the
         * speed, one nearer gives none, and the range is Improved Judgement's 30. At the W3 master nothing casts 87173:
         * `d20=none,d10=none,d25=none,d40=out-of-range` (BUG). INVALID when the stage did not teach Long Arm of the
         * Law, a Camel was not at its step's distance, or the Judgement at 10 yards was refused; a refusal at 20 or
         * 25 yards reads its token and BUG (at 25 yards that is the proof of Improved Judgement's range).
         */
        class PaladinLongArmOfTheLaw : public PaladinSealScenario
        {
        public:
            PaladinLongArmOfTheLaw() : PaladinSealScenario("paladin-long-arm-of-the-law", 2070, "longArm") {}

        protected:
            /// Judgement: his stage teaches it.
            std::vector<uint32> KitSpells() const override { return { kJudgement }; }

            /// The path's ranks (Improved Judgement rank 2 among them: Long Arm's prerequisite), then Long Arm of the
            /// Law rank 2 (tier 2: ten points in the tree before it).
            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return PaladinTalents(Appended(RetPath(), { kLongArmRankTwo }));
            }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps;
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    steps.push_back(Wait(kStepMs));
                }
                return steps;
            }

            std::vector<SpellPrint> Prints() const override { return LongArmPrints(); }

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
                if (!p || !camel || k == kLastStep)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (k == kFirstStep)
                {
                    reads["taught"] = p->Auras().HasAura(kLongArmRankTwo) ? 1 : 0;
                    reads["sealed"] = EnterSeal(*p, kSealOfTruth) ? 1 : 0;
                }
                p->Auras().RemoveAurasDueToSpell(kLongArmSpeed);
                float const centre = Away(*p, *camel, kYards[k]);
                reads["centre"] = int64(std::lround(centre * 100.0f));
                camel->SetHealth(camel->GetMaxHealth());
                HoldInCombat(*p, *camel);
                ReadyCast(*p, kJudgement);
                ArmSealRolls(*p);
                reads["rate0"] = int64(std::lround(p->GetSpeedRate(MOVE_RUN) * 100.0f));
                reads["cast"] = CastAsHandler(p, kJudgement, camel, uint8(k + 1)) ? 1 : 0;
                p->Combat().AttackStop();
                reads["buff"] = Holds(p, kLongArmSpeed);
                reads["rate1"] = int64(std::lround(p->GetSpeedRate(MOVE_RUN) * 100.0f));
                SpellAuraHolder const* holder = p->Auras().GetSpellAuraHolder(kLongArmSpeed);
                reads["ms"] = holder ? int64(holder->GetAuraDuration()) : -1;
                m_rec.Note("step " + U(k + 1) + ": the Camel " + U(kYards[k]) + " yards ahead, the speed " +
                           (reads["buff"] ? "stands on him" : "is not on him"));
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " +
                           U(uint32(kSteps)) + ")";
                }
                if (Kept(st, kFirstStep, "taught") != 1 || Kept(st, kFirstStep, "sealed") != 1)
                {
                    return "INVALID(the stage did not teach Long Arm of the Law (" + U(kLongArmRankTwo) +
                           ") or Seal of Truth did not hold)";
                }
                std::string tokens[kSteps - 1];
                bool ok = true;
                for (uint32 k = kFirstStep; k < kLastStep; ++k)
                {
                    // the Camel stands at the step's yards between the centres, the height of the ground adding a
                    // little
                    int64 const centre = Kept(st, k, "centre");
                    if (centre < int64(kYards[k]) * 100 || centre > int64(kYards[k]) * 100 + kCentreSlack)
                    {
                        return "INVALID(the Camel of step " + U(k + 1) + " stands " + std::to_string(centre) +
                               " hundredths of a yard away, not " + U(kYards[k]) + ")";
                    }
                    bool const judged = !HitAmounts(k, kTruthJudgement).empty();
                    bool const buff = Kept(st, k, "buff") == 1;
                    std::string token;
                    if (!judged)
                    {
                        token = RefusalName(CastFailedResult(k, kJudgement));
                    }
                    else if (buff)
                    {
                        token = U(kLongArmSpeed) + ":+" + std::to_string(Kept(st, k, "rate1") - Kept(st, k, "rate0")) +
                                ":" + std::to_string(Kept(st, k, "ms"));
                    }
                    else
                    {
                        token = "none";
                    }
                    tokens[k] = token;
                    ok = ok && token == kWanted[k];
                    if (kWanted[k] == std::string("none") && !judged)
                    {
                        return "INVALID(the Judgement at " + U(kYards[k]) + " yards was refused: " + token + ")";
                    }
                }
                std::string const value = "d20=" + tokens[kFirstStep] + ",d10=" + tokens[kNearStep] + ",d25=" +
                                          tokens[kReachStep] + ",d40=" + tokens[kBeyondStep];
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "a Judgement at a target 15 yards or more from him (centre to centre) gives him 87173, 45 "
                       "percent more run speed for 4 s, at Long Arm of the Law's chance (100 at rank 2); one at ten "
                       "yards gives none; Judgement reaches 30 yards with Improved Judgement rank 2 and is refused for "
                       "range at 40)";
            }

        private:
            /// The Camel moved to `yards` ahead of him on his line, at the height of the ground there (CamelAt); the
            /// distance between their centres.
            float Away(Player& p, Creature& camel, uint32 yards)
            {
                float const x = p.Where().X() + float(yards);
                float const y = p.Where().Y();
                return CamelAt(p, camel, float(yards), Ground(x, y, camel.Where().Z()));
            }

            /// Judgement of Truth, the judgement of Seal of Truth.
            static constexpr uint32 kTruthJudgement = 31804;
            /// Long Arm of the Law's second rank, and the speed it gives.
            static constexpr uint32 kLongArmRankTwo = 87172;
            static constexpr uint32 kLongArmSpeed = 87173;
            static constexpr uint32 kStepMs = 2500;
            static constexpr uint32 kFirstStep = 0;
            static constexpr uint32 kNearStep = 1;
            static constexpr uint32 kReachStep = 2;
            static constexpr uint32 kBeyondStep = 3;
            static constexpr uint32 kLastStep = 4;
            static constexpr size_t kSteps = 5;
            /// The yards of each step's Camel from him, and the hundredths of a yard the ground's height may add to the
            /// distance between their centres.
            static constexpr uint32 kYards[kSteps] = { 20, 10, 25, 40, 0 };
            static constexpr int64 kCentreSlack = 150;
            /// What each step's token reads at head.
            static constexpr char const* kWanted[kSteps] = { "87173:+45:4000", "none", "87173:+45:4000",
                                                              "out-of-range", "" };
        };
    }

    void RegisterPaladinLongArmOfTheLawScenarios(Runner& r)
    {
        r.Register(new PaladinLongArmOfTheLaw());
    }
}
