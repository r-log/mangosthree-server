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

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosPaladinJudgement.cpp
 * @brief The scenarios of Judgement (2025) and of Judgement of Truth (2026): the judgement each seal casts, the seal
 * kept, the cooldown and the refusals; and the part of Judgement of Truth's damage that each application of Censure
 * adds, with what the seal makes of the hit.
 */

namespace Harness
{
    using namespace PaladinScenarios;

    namespace
    {
        /// The fingerprints of what scenarios 2025 and 2026 cast or reach beyond the base prints (the seals, the auras
        /// and what they trigger): Judgement (20271) and the three it casts (Judgement of Truth 31804, of Justice and
        /// Insight 54158, of Righteousness 20187) and Judgements of the Wise (31878), which the scenarios print and
        /// never stage (a talent: his stage holds none), as prints.py writes them from the client data.
        std::vector<SpellPrint> const& JudgementPrints()
        {
            static std::vector<SpellPrint> const prints = PaladinPrints(
            {
// 20271: 26 fields, fnv cea984e9
{ 20271, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectBasePoints", 2 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 31804: 26 fields, fnv f546586c
{ 31804, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1046764061 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 54158: 26 fields, fnv 78e37b50
{ 54158, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1048576000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 20187: 49 fields, fnv 9cdb474d
{ 20187, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1050924810 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 1 }, { "eff2.Effect", 3 }, { "eff2.EffectBasePoints", 108 }, { "eff2.EffectBonusCoefficient", 1030590824 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectRealPointsPerLevel", 1099956224 }, { "eff2.EffectIndex", 2 } } },
// 31878: 72 fields, fnv 5f518357
{ 31878, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 60 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", -1500 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 11 }, { "eff1.EffectSpellClassMask.Flags", 1266637395197952 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 55 }, { "eff2.EffectBasePoints", 8 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
            });
            return prints;
        }

        /// The three judgements a seal casts through Judgement: Judgement of Truth, of Righteousness and the one of the
        /// seals that name none (Justice, Insight).
        constexpr uint32 kTruthJudgement = 31804;
        constexpr uint32 kRighteousnessJudgement = 20187;
        constexpr uint32 kSealJudgement = 54158;

        /// What `reads` keeps of his powers: `ap` (the larger of the melee and the ranged attack power, which the done
        /// step takes the attack power share of) and `sp` (his Holy spell power, which it takes the spell power share
        /// of).
        void ReadPowers(Player& p, std::map<std::string, int64>& reads)
        {
            reads["ap"] = int64(std::max(p.GetTotalAttackPowerValue(BASE_ATTACK),
                                         p.GetTotalAttackPowerValue(RANGED_ATTACK)));
            reads["sp"] = int64(std::max(p.Combat().SpellBaseDamageBonusDone(SPELL_SCHOOL_MASK_HOLY), 0));
        }

        /// His attack power written to its field as `power` and read back whole (ReadPowers): the field the done step
        /// reads, his multiplier and bonus taken off so that the total is the number.
        void StageAttackPower(Player& p, int32 power, std::map<std::string, int64>& reads)
        {
            p.SetInt32Value(UNIT_FIELD_ATTACK_POWER, power);
            p.SetInt32Value(UNIT_FIELD_ATTACK_POWER_MOD_POS, 0);
            p.SetFloatValue(UNIT_FIELD_ATTACK_POWER_MULTIPLIER, 0.0f);
            ReadPowers(p, reads);
        }

        /// The amount of a damage log as HitAmounts writes it (`<amount>`, `c` added for a crit).
        uint32 AmountOf(std::string const& log)
        {
            return uint32(std::strtoul(log.c_str(), NULL, 10));
        }

        /// Whether a damage log as HitAmounts writes it is a crit.
        bool CritOf(std::string const& log)
        {
            return !log.empty() && log[log.size() - 1] == 'c';
        }

        /**
         * S2025 `paladin-judgement`: a level 85 human paladin with no talents, taught Judgement (20271), a two-hander
         * (3.6 s) in his hands and 1500 spell power as an item adds it, and two Camels: one three yards ahead and one
         * thirty. Six steps 2.5 s apart, each acting at its start: his attack power written to its field (10040) and
         * his Holy spell power read back, every roll of the cast and of what it starts made a plain hit (ArmSealRolls,
         * so no crit), his Judgement made ready and his mana full (ReadyCast), and the cast made as the cast handler
         * makes it (CastAsHandler):
         *  - 0 to 3: Seal of Truth, of Righteousness, of Justice and of Insight entered in turn (the one before taken
         *    off), Judgement at the first Camel;
         *  - 4: every seal taken off, Judgement at the first Camel;
         *  - 5: Seal of Truth entered, Judgement at the second Camel, the distant one.
         * Steps 0 to 3 read the judgement that dealt damage in the step (its damage log names it: a triggered judgement
         * has no visual, so it sends no SPELL_GO); that log against the number the client data gives it, whole at the
         * engine's own truncations (1, plus the whole spell power share of his Holy spell power, plus the whole attack
         * power share of his attack power: 31804 0.223 and 0.142, 20187 0.32 and 0.2, 54158 0.25 and 0.16; one point
         * either side is allowed for the float product of the shares; one log, no crit); the seal on him at the read;
         * and the seconds left of his cooldown of Judgement right after the cast (8000 ms in the data: 8, or 7 when
         * the wall clock turns between the cast and the read). Steps 4 and 5 read the refusal of the cast, which must
         * come with no judgement.
         *
         * `judgement`: `judged=<the judgement each seal's cast dealt>,kept=<the seal on him at the read>,dmg=<exact, or
         * the amount and the number wanted>,cd=<seconds>,none=<refusal>,range=<refusal>`. OK at
         * `judged=31804/20187/54158/54158,kept=1/1/1/1,dmg=exact/exact/exact/exact,cd=8/8/8/8,none=caster-aurastate,
         * range=out-of-range` (one line): Judgement casts the judgement of the seal he holds and keeps the seal, stores
         * its 8 s cooldown, and is refused with no seal (caster aura state 5) and at thirty yards (its range is ten).
         * At the W1a master the dummy effect of Judgement has no handler: no judgement is cast
         * (`judged=none/none/none/none`, BUG).
         */
        class PaladinJudgement : public PaladinSealScenario
        {
        public:
            PaladinJudgement() : PaladinSealScenario("paladin-judgement", 2025, "judgement") {}

        protected:
            /// Judgement: his stage teaches it.
            std::vector<uint32> KitSpells() const override { return { kJudgement }; }

            /// The spell power an item of that much adds, on top of what his intellect gives.
            int32 SpellPower() const override { return kStagedSpellPower; }

            /// Seal of Insight's heal could reach his health: the plan declares it (the seal's own scenario proves it
            /// does not come from a Judgement).
            bool Heals() const override { return true; }

            /// The second Camel: kSecondCamelAhead yards beyond the first one, on his line.
            std::vector<std::pair<float, float> > ExtraTargets() const override
            {
                return { { kSecondCamelAhead, 0.0f } };
            }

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
                    steps.push_back(Wait(kStepMs));
                }
                return steps;
            }

            std::vector<SpellPrint> Prints() const override { return JudgementPrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (!p || !camel)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (atRead)
                {
                    // the seal he holds at the cast's end, and what is left armed dropped (every roll of the act was
                    // made by now, 300 ms after it)
                    reads["kept"] = kSealAt[k] ? Holds(p, kSealAt[k]) : -1;
                    DropForced();
                    return;
                }
                Creature* target = k == kRangeStep && st.targets.size() > 1 ? Get(st.targets[1]) : camel;
                if (!target)
                {
                    return;
                }
                SealsOff(*p);
                reads["entered"] = kSealAt[k] ? (EnterSeal(*p, kSealAt[k]) ? 1 : 0) : 1;
                target->SetHealth(target->GetMaxHealth());
                StageAttackPower(*p, kAttackPower, reads);
                ReadyCast(*p, kJudgement);
                ArmSealRolls(*p);
                reads["cast"] = CastAsHandler(p, kJudgement, target, uint8(k + 1)) ? 1 : 0;
                reads["cd"] = int64(p->GetSpellCooldownDelay(kJudgement));
                m_rec.Note("step " + U(k + 1) + ": " + (kSealAt[k] ? "seal " + U(kSealAt[k]) : std::string("no seal")) +
                           (reads["entered"] ? " held" : " NOT held") + ", attack power " + U(uint32(reads["ap"])) +
                           ", Holy spell power " + U(uint32(reads["sp"])) + ", the cast " +
                           (reads["cast"] ? "was taken" : "was refused by the spellbook"));
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " +
                           U(uint32(kSteps)) + ")";
                }
                if (!m_hands || st.targets.size() < 2)
                {
                    return "INVALID(his two-hander did not hold or the second Camel was not spawned; the notes name "
                           "which)";
                }
                bool entered = true;
                bool cast = true;
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    entered = entered && Kept(st, k, "entered") == 1;
                    cast = cast && Kept(st, k, "cast") != 0;
                }
                if (!entered)
                {
                    return "INVALID(a seal was not held after its own cast; the notes name the step)";
                }
                if (!cast)
                {
                    return "INVALID(the spellbook refused Judgement)";
                }

                std::string judged;
                std::string kept;
                std::string damage;
                std::string cooldown;
                bool ok = true;
                for (uint32 k = kTruthStep; k <= kInsightStep; ++k)
                {
                    std::string const named = JudgedText(k);
                    uint32 const wantedSpell = kJudgementOf[k];
                    // the damage log of the spell wanted: one log, no crit, the number the data gives
                    std::vector<std::string> const logs = HitAmounts(k, wantedSpell);
                    int64 const want = WantedDamage(wantedSpell, Kept(st, k, "sp"), Kept(st, k, "ap"));
                    std::string word = "none";
                    bool exact = false;
                    if (logs.size() == 1)
                    {
                        uint32 const seen = AmountOf(logs[0]);
                        exact = !CritOf(logs[0]) && int64(seen) + 1 >= want && int64(seen) <= want + 1;
                        word = exact ? std::string("exact") : U(seen) + (CritOf(logs[0]) ? "c" : "") + "of" +
                                                              std::to_string(want);
                    }
                    else if (!logs.empty())
                    {
                        word = U(uint32(logs.size())) + "logs";
                    }
                    int64 const seconds = Kept(st, k, "cd");
                    std::string const cd = seconds == 7 || seconds == 8 ? std::string("8") : std::to_string(seconds);
                    judged += (k ? "/" : "") + named;
                    kept += (k ? "/" : "") + std::to_string(Kept(st, k, "kept"));
                    damage += (k ? "/" : "") + word;
                    cooldown += (k ? "/" : "") + cd;
                    ok = ok && named == U(wantedSpell) && Kept(st, k, "kept") == 1 && exact && cd == "8";
                }
                std::string const none = RefusalOf(kNoSealStep);
                std::string const range = RefusalOf(kRangeStep);
                ok = ok && none == "caster-aurastate" && range == "out-of-range";
                std::string const value = "judged=" + judged + ",kept=" + kept + ",dmg=" + damage + ",cd=" + cooldown +
                                          ",none=" + none + ",range=" + range;
                std::string const detail =
                    "Judgement casts the judgement of the seal he holds (31804 under Truth, 20187 under Righteousness, "
                    "54158 under Justice and Insight), each worth 1 + its spell power share + its attack power share, "
                    "keeps the seal, stores its 8 s cooldown, is refused with no seal (caster aura state) and at "
                    "thirty yards (out of range), and a refused cast casts no judgement";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// The judgements that dealt damage to the Camel in step `k`'s windows (their damage logs name them: a
            /// judgement has no visual, so it sends no SPELL_GO when it is triggered), joined by `+`; `none` for none.
            std::string JudgedText(uint32 k) const
            {
                std::string text;
                for (uint32 spell : { kTruthJudgement, kRighteousnessJudgement, kSealJudgement })
                {
                    if (!HitAmounts(k, spell).empty())
                    {
                        text += (text.empty() ? "" : "+") + U(spell);
                    }
                }
                return text.empty() ? std::string("none") : text;
            }

            /// The refusal of step `k`'s cast as the trace names it, `+judged` added when it cast a judgement all the
            /// same.
            std::string RefusalOf(uint32 k) const
            {
                std::string const judged = JudgedText(k);
                return RefusalName(CastFailedResult(k, kJudgement)) + (judged == "none" ? std::string() : "+" + judged);
            }

            /// The damage the data gives `spell` at the done step: 1, plus the whole number of his Holy spell power
            /// times its spell power share, plus the whole number of the attack power share times his attack power
            /// (31804's text: $1+0.223*$SPH+0.142*$AP; 20187's: 1+0.2*$AP+0.32*$SPH; 54158's effect: 0.25 and 0.16).
            static int64 WantedDamage(uint32 spell, int64 spellPower, int64 attackPower)
            {
                float spellShare = 0.25f;
                float attackShare = 0.16f;
                if (spell == kTruthJudgement)
                {
                    spellShare = 0.223f;
                    attackShare = 0.142f;
                }
                else if (spell == kRighteousnessJudgement)
                {
                    spellShare = 0.32f;
                    attackShare = 0.2f;
                }
                return 1 + int64(int32(float(spellPower) * spellShare)) +
                       int64(int32(attackShare * float(attackPower)));
            }

            static constexpr uint32 kStepMs = 2500;
            static constexpr size_t kSteps = 6;
            static constexpr uint32 kTruthStep = 0;
            static constexpr uint32 kInsightStep = 3;
            static constexpr uint32 kNoSealStep = 4;
            static constexpr uint32 kRangeStep = 5;
            static constexpr int32 kAttackPower = 10040;
            static constexpr int32 kStagedSpellPower = 1500;
            /// Yards from the first Camel to the second one: thirty from him (Judgement's range is ten).
            static constexpr float kSecondCamelAhead = 27.0f;
            /// The seal each step enters, 0 for none, and the judgement it wants.
            static constexpr uint32 kSealAt[kSteps] =
            {
                kSealOfTruth, kSealOfRighteousness, kSealOfJustice, kSealOfInsight, 0, kSealOfTruth
            };
            static constexpr uint32 kJudgementOf[kSteps] =
            {
                kTruthJudgement, kRighteousnessJudgement, kSealJudgement, kSealJudgement, 0, 0
            };

            bool m_hands = false;
        };

        /**
         * S2026 `paladin-judgement-of-truth`: a level 85 human paladin with no talents, taught Judgement, a two-hander
         * in his hands held to one damage and Seal of Truth on him (entered at step 0), and a Camel three yards ahead.
         * Thirteen steps 2.5 s apart; for each count B of 0 to 5 two of them:
         *  - a stack step: Censure taken off the Camel, then B white swings forced to plain hits (every roll of the
         *    swing and of what the seal casts for it armed), which leave B stacks of his Censure on the Camel;
         *  - a judge step: the stacks read before the act, Judgement made ready and cast at the Camel (every roll a
         *    plain hit, so no crit); the Camel's damage logs read at the step's windows, the stacks again at its read.
         * His attack power and spell power are the stage's own (read and noted, not written: the extra hit's weapon
         * damage and Judgement's hit then share them at every count).
         * Judgement of Truth's hit takes 20% more for each of his stacks on the Camel (31804's text), counted before
         * the hit; the seal's proc then casts Censure (one stack more, five at most) and, with a stack before the
         * hit, the extra hit (42463) at the stacks before the hit over 5 of its weapon damage. So the damage over the
         * damage at B = 0 is 1 + 0.2 B; the stacks after are B + 1 up to 5; and 42463's hit over the hit at B = 5 is
         * B / 5.
         *
         * `judgementOfTruth`: `ratio=<B>:<the hit at B over the hit at 0, one decimal>,stackAfter=<the stacks after
         * each judgement>,sot=<the stacks before the hit that 42463 was cast at, read from its size, or none>`. OK at
         * `ratio=0:1.0/1:1.2/2:1.4/3:1.6/4:1.8/5:2.0,stackAfter=1/2/3/4/5/5,sot=none/1/2/3/4/5` (one line). At the W1a
         * master the dummy effect of Judgement has no handler, so no Judgement of Truth is cast and the swings' stacks
         * stand (`ratio=none,stackAfter=0/1/2/3/4/5,sot=none/none/none/none/none/none`, BUG).
         */
        class PaladinJudgementOfTruth : public PaladinSealScenario
        {
        public:
            PaladinJudgementOfTruth()
                : PaladinSealScenario("paladin-judgement-of-truth", 2026, "judgementOfTruth") {}

        protected:
            /// Judgement: his stage teaches it.
            std::vector<uint32> KitSpells() const override { return { kJudgement }; }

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
                    steps.push_back(Wait(kStepMs));
                }
                return steps;
            }

            std::vector<SpellPrint> Prints() const override { return JudgementPrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (!p || !camel)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (atRead)
                {
                    // the stacks the act left, and what is left armed dropped (every roll of the act was made by now)
                    reads["after"] = int64(StacksOf(*p, *camel, kCensure));
                    DropForced();
                    return;
                }
                if (k == kSetupStep)
                {
                    SealsOff(*p);
                    reads["seal"] = EnterSeal(*p, kSealOfTruth) ? 1 : 0;
                    camel->Auras().RemoveAurasDueToSpell(kCensure);
                    m_rec.Note("he enters Seal of Truth: " + std::string(Word(reads["seal"] != 0)) +
                               "; the main hand held to " + U(HoldWeaponDamage(*p)));
                    return;
                }
                camel->SetHealth(camel->GetMaxHealth());
                HoldWeaponDamage(*p);
                if (IsStackStep(k))
                {
                    camel->Auras().RemoveAurasDueToSpell(kCensure);
                    for (uint32 swing = 0; swing < CountOf(k); ++swing)
                    {
                        WhiteHit(*p, *camel);
                    }
                    m_rec.Note("stack step " + U(k) + ": " + U(CountOf(k)) + " swings");
                    return;
                }
                reads["before"] = int64(StacksOf(*p, *camel, kCensure));
                ReadPowers(*p, reads);
                ReadyCast(*p, kJudgement);
                ArmSealRolls(*p);
                reads["cast"] = CastAsHandler(p, kJudgement, camel, uint8(k + 1)) ? 1 : 0;
                m_rec.Note("judge step " + U(k) + ": the Camel held " + U(uint32(reads["before"])) +
                           " stacks of Censure before it, attack power " + U(uint32(reads["ap"])) +
                           ", Holy spell power " + U(uint32(reads["sp"])) + ", the cast " +
                           (reads["cast"] ? "was taken" : "was refused by the spellbook"));
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " +
                           U(uint32(kSteps)) + ")";
                }
                if (!m_hands || Kept(st, kSetupStep, "seal") != 1)
                {
                    return "INVALID(his two-hander or Seal of Truth did not hold; the notes name which)";
                }
                bool cast = true;
                bool staged = true;
                for (uint32 count = 0; count <= kMostStacks; ++count)
                {
                    uint32 const k = JudgeStep(count);
                    cast = cast && Kept(st, k, "cast") != 0;
                    staged = staged && Kept(st, k, "before") == int64(count);
                }
                if (!cast)
                {
                    return "INVALID(the spellbook refused Judgement)";
                }
                if (!staged)
                {
                    return "INVALID(the swings did not leave 0 to 5 stacks of Censure before each Judgement: " +
                           StacksText(st, "before") + ")";
                }

                std::vector<int64> hit(kMostStacks + 1, -1);
                std::vector<int64> extra(kMostStacks + 1, -1);
                bool crit = false;
                for (uint32 count = 0; count <= kMostStacks; ++count)
                {
                    uint32 const k = JudgeStep(count);
                    std::vector<std::string> const logs = HitAmounts(k, kTruthJudgement);
                    if (logs.size() == 1)
                    {
                        hit[count] = int64(AmountOf(logs[0]));
                        crit = crit || CritOf(logs[0]);
                    }
                    std::vector<std::string> const extras = HitAmounts(k, kSealOfTruthHit);
                    if (!extras.empty())
                    {
                        extra[count] = int64(AmountOf(extras[0]));
                    }
                }
                if (crit)
                {
                    return "INVALID(a Judgement of Truth crit although every roll was armed to a plain hit)";
                }

                std::string ratios = "none";
                if (hit[0] > 0)
                {
                    ratios.clear();
                    for (uint32 count = 0; count <= kMostStacks; ++count)
                    {
                        char text[32];
                        std::snprintf(text, sizeof(text), "%u:%.1f", count,
                                      hit[count] > 0 ? double(hit[count]) / double(hit[0]) : 0.0);
                        ratios += (count ? "/" : "") + std::string(text);
                    }
                }
                // the extra hit's size over the hit at five stacks gives the stacks before the hit it was cast at
                std::string extras;
                bool extraOk = true;
                int64 const full = extra[kMostStacks];
                for (uint32 count = 0; count <= kMostStacks; ++count)
                {
                    std::string word = "none";
                    if (extra[count] > 0 && full > 0)
                    {
                        int64 const measured = (int64(kMostStacks) * extra[count] + full / 2) / full;
                        word = std::to_string(measured);
                        // the stacks before the hit over 5 of the hit at 5, to within 5 points of a whole-number cut
                        int64 const off = int64(kMostStacks) * extra[count] - int64(count) * full;
                        extraOk = extraOk && count > 0 && measured == int64(count) && off <= 5 && off >= -5;
                    }
                    else
                    {
                        extraOk = extraOk && count == 0 && extra[count] < 0;
                    }
                    extras += (count ? "/" : "") + word;
                }
                std::string const after = StacksText(st, "after");
                std::string const value = "ratio=" + ratios + ",stackAfter=" + after + ",sot=" + extras;
                bool const ok = ratios == "0:1.0/1:1.2/2:1.4/3:1.6/4:1.8/5:2.0" && after == "1/2/3/4/5/5" && extraOk;
                std::string const detail =
                    "Judgement of Truth is cast by Judgement under Seal of Truth and deals 20% more for each stack of "
                    "his Censure on the Camel before the hit (" + HitText(hit) + " with 0 to 5), its hit applies "
                    "Censure (one stack more, five at most) and the seal's extra hit, 42463, at the stacks before the "
                    "hit over 5 of its weapon damage (" + std::to_string(full) + " at 5)";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// Whether step `k` is a stack step (an odd step); the judge steps are the even ones after the setup.
            static bool IsStackStep(uint32 k) { return (k % 2) == 1; }

            /// The count B of a stack step `k` (the step 1 + 2 B): its swings.
            static uint32 CountOf(uint32 k) { return (k - 1) / 2; }

            /// The judge step of the count `count`.
            static uint32 JudgeStep(uint32 count) { return 2 + 2 * count; }

            /// The stacks each judge step kept under `name`, joined by `/`.
            static std::string StacksText(St const& st, char const* name)
            {
                std::vector<int64> values;
                for (uint32 count = 0; count <= kMostStacks; ++count)
                {
                    values.push_back(Kept(st, JudgeStep(count), name));
                }
                return Slashed(values);
            }

            /// The hits of Judgement of Truth at 0 to 5 stacks, joined by `/`.
            static std::string HitText(std::vector<int64> const& hit)
            {
                return Slashed(hit);
            }

            static constexpr uint32 kSealOfTruthHit = 42463;
            static constexpr uint32 kStepMs = 2500;
            static constexpr uint32 kSetupStep = 0;
            /// Censure holds five stacks at most.
            static constexpr uint32 kMostStacks = 5;
            static constexpr size_t kSteps = 13;

            bool m_hands = false;
        };
    }

    void RegisterPaladinJudgementScenarios(Runner& r)
    {
        r.Register(new PaladinJudgement());
        r.Register(new PaladinJudgementOfTruth());
    }
}
