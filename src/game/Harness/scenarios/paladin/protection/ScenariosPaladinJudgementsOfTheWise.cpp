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

#include "Harness/AnnouncedCasts.h"
#include "Harness/scenarios/paladin/PaladinScenarioHelpers.h"
#include "Harness/scenarios/paladin/protection/ProtectionPathPrints.h"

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
        /// The fingerprints of what scenario 2177 casts, learns or puts on him beyond the prints of the Protection
        /// path: Judgement (20271) and the judgements it casts (Judgement of Truth 31804, 54158 for the seals that name
        /// none), the mana of Judgements of the Wise (31930), Replenishment (57669), which it no longer gives, and
        /// Judgements of the Bold (89901) with its mana (89906), which stays behind a Judgement that landed, as
        /// prints.py writes them from the client data.
        std::vector<SpellPrint> const& JudgementsOfTheWisePrints()
        {
            static std::vector<SpellPrint> const prints = ProtectionPathPrints(
            {
// 20271: 26 fields, fnv cea984e9
{ 20271, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectBasePoints", 2 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 31804: 26 fields, fnv f546586c
{ 31804, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1046764061 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 54158: 26 fields, fnv 78e37b50
{ 54158, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1048576000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 31930: 26 fields, fnv 7393bf11
{ 31930, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 24 }, { "eff0.EffectAuraPeriod", 1000 }, { "eff0.EffectBasePoints", 30 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 57669: 26 fields, fnv b2f8c526
{ 57669, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 24 }, { "eff0.EffectAuraPeriod", 1000 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 12 }, { "eff0.ImplicitTarget_0", 56 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 89901: 26 fields, fnv 54f2d9cc
{ 89901, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 25 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 89906: 26 fields, fnv 72e26b0b
{ 89906, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 24 }, { "eff0.EffectAuraPeriod", 1000 }, { "eff0.EffectBasePoints", 25 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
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
         * `judgementsOfTheWise`: `hit=<31930 cast by the landed Judgement>,miss=<31930 cast by the missed
         * one>,replenish=<57669 held after the landed one>,bold=<89906 cast by the landed one>/<by the missed one>`
         * (casts, not auras: no player has both talents, and the one mana aura takes the other's place). OK at
         * `hit=1,miss=1,replenish=0,bold=1/0`: the talent gives its mana for a Judgement used, a missed one too, and no
         * Replenishment (Communion's); Judgements of the Bold gives its own mana only for the one that landed. On world
         * database 22.16.050 and the old code the talent paid nothing: its legacy dummy-proc row answers only for a
         * Judgement (category 1210), whose hit has no damage, and the talent has no proc row, so neither the hit nor
         * the cast end passes the hit-kind test (BUG): `hit=0,miss=0,replenish=0,bold=1/0` (`replenish=0` reads the
         * same on both trees). INVALID when the stage did not teach 31878, Seal of Truth or 89901 did not hold, a
         * Judgement was refused, the first did not deal its judgement or the second dealt one.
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
                           ", the mana aura " + U(kWiseMana) + (reads["wise"] ? " cast" : " not cast"));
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
            /// roll of the cast a miss, his own attack stopped after it; the mana it gave is kept under `wise`
            /// and `bold` (cast in the act) and `replenish` (held after it).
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
                size_t const from = m_rec.Packets().size();
                reads["cast"] = CastAsHandler(&p, kJudgement, &camel, uint8(k + 1)) ? 1 : 0;
                p.Combat().AttackStop();
                reads["wise"] = CastsSince(m_rec, from, p, kWiseMana) > 0 ? 1 : 0;
                reads["replenish"] = Holds(&p, kReplenishment);
                reads["bold"] = CastsSince(m_rec, from, p, kBoldMana) > 0 ? 1 : 0;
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

        /**
         * S3770 `paladin-judgement-announced`: the stage of S2177 and two Judgements that land, the first under Seal of
         * Truth (its judgement is 31804), the second under Seal of Insight (54158). Both judgements are triggered casts
         * with no visual, no missile speed and no channel.
         *
         * `announced`: for each judgement `casts=<SPELL_START>/<SPELL_GO>,flags=<start's>/<go's>,time=<the start's cast
         * time>,count=<start's cast count>/<go's>`, joined by `;`. OK at one start and one go each with the flags of a
         * hidden cast (0xb and 0x109), no cast time and no cast count; before those casts were announced
         * `casts=0/0,flags=-/-,time=-,count=-/-` (BUG).
         */
        class PaladinJudgementAnnounced : public PaladinSealScenario
        {
        public:
            PaladinJudgementAnnounced() : PaladinSealScenario("paladin-judgement-announced", 3770, "announced") {}

        protected:
            std::vector<uint32> KitSpells() const override { return { kJudgement }; }
            std::vector<std::pair<uint32, uint32> > Talents() const override { return PaladinTalents(ProtPath()); }
            std::vector<Step> Steps() const override { return { Wait(kStepMs), Wait(kStepMs), Wait(kEndMs) }; }
            std::vector<SpellPrint> Prints() const override { return JudgementsOfTheWisePrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (k >= kJudgements)
                {
                    return;
                }
                if (atRead)
                {
                    DropForced();
                    m_read[k] = AnnouncedCasts(m_rec, m_from, k == 0 ? kTruthJudgement : kInsightJudgement);
                    return;
                }
                if (!p || !camel)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                reads["sealed"] = EnterSeal(*p, k == 0 ? kSealOfTruth : kSealOfInsight) ? 1 : 0;
                camel->SetHealth(camel->GetMaxHealth());
                HoldInCombat(*p, *camel);
                ReadyCast(*p, kJudgement);
                ArmSealRolls(*p);
                m_from = m_rec.Packets().size();
                reads["cast"] = CastAsHandler(p, kJudgement, camel, uint8(k + 1)) ? 1 : 0;
                p->Combat().AttackStop();
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run)";
                }
                for (uint32 k = 0; k < kJudgements; ++k)
                {
                    if (Kept(st, k, "sealed") != 1 || Kept(st, k, "cast") != 1)
                    {
                        return "INVALID(a seal did not hold or the spellbook refused a Judgement)";
                    }
                }
                std::string const value = m_read[0].Value() + ";" + m_read[1].Value();
                bool const ok = m_read[0].Hidden(1) && m_read[1].Hidden(1);
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "each judgement is announced once, hidden, with no cast time and no cast count)";
            }

        private:
            static constexpr uint32 kTruthJudgement = 31804;
            static constexpr uint32 kInsightJudgement = 54158;
            static constexpr uint32 kJudgements = 2;
            static constexpr uint32 kStepMs = 2500;
            static constexpr uint32 kEndMs = 1000;
            static constexpr size_t kSteps = 3;

            size_t m_from = 0;
            AnnouncedCasts m_read[kJudgements];
        };
    }

    void RegisterPaladinJudgementsOfTheWiseScenarios(Runner& r)
    {
        r.Register(new PaladinJudgementsOfTheWise());
        r.Register(new PaladinJudgementAnnounced());
    }
}
