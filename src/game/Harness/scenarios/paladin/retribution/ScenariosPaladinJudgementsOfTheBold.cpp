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
 * @file ScenariosPaladinJudgementsOfTheBold.cpp
 * @brief The scenario of the Retribution talent Judgements of the Bold (2068): the mana aura a Judgement gives, its
 * ten ticks and the refresh that keeps the tick phase.
 */

namespace Harness
{
    using namespace PaladinScenarios;

    namespace
    {
        /// The fingerprints of what scenario 2068 casts, learns or puts on him beyond the base prints: Judgement
        /// (20271) and the judgements it casts (Judgement of Truth 31804; 54158 for the seals that name none), the
        /// Retribution tree's primary spells and mastery (Templar's Verdict 85256, Sheath of Light 53503, Two-Handed
        /// Weapon Specialization 20113, Judgements of the Bold 89901 and the mana it gives 89906, Hand of Light 76672
        /// and its hit 96172) and the ranks of RetPath (Crusade 31868 and its trigger 94686, Improved Judgement 87175,
        /// Guardian's Favor 20175, Rule of Law 87461), as prints.py writes them from the client data.
        std::vector<SpellPrint> const& JudgementsOfTheBoldPrints()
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
            });
            return prints;
        }

        /**
         * S2068 `paladin-judgements-of-the-bold`: a level 85 human paladin who has learned the Retribution path
         * (RetPath: Crusade, Improved Judgement, Guardian's Favor, Rule of Law, five points a tier), so that the tree
         * names Retribution his primary one and teaches Judgements of the Bold (89901), taught Judgement (20271), Seal
         * of Truth on him (entered at step 0) and a Camel three yards ahead. No gear (a Judgement takes his attack
         * power and spell power, not a weapon). Each Judgement is cast at the Camel as the cast handler makes it, its
         * rolls made plain hits (ArmSealRolls), his Judgement made ready and his mana full for the cast, his mana set
         * to 5000 after it (so the energize has room), his own attack stopped; each is proved by the damage log of
         * Judgement of Truth (31804) in its step's windows. Four steps:
         *  - 0 (11 s): Judgement; the 89906 holder read at the act (held, the amount of its tick, its time left), and
         *    every tick of 89906 in the step's windows read from the periodic log (SMSG_PERIODICAURALOG, the paladin's
         *    own energize);
         *  - 1 (4.5 s): the first holder is gone by now (read); Judgement again, and the four ticks it makes before
         *    the next step;
         *  - 2 (11.5 s): the holder's time to its next tick and its time left read, Judgement a third time (4.5 s
         *    into the second holder, 0.5 s before its fifth tick), and the same two read again right after the cast,
         *    in the same act (no update runs between): the engine's re-application of a periodic aura keeps the tick
         *    that was due and gives the holder its whole duration after it (UnitAuras.cpp CarryPeriodicTimers);
         *  - 3 (1 s): the last read.
         * One tick is a tenth of 25 percent of his base mana (89906's effect: 25 percent over its 10 ticks of 1000 ms,
         * the text "Gain $s1% of your base mana over $d"), its fraction carried to the next tick: 585 and 586 by turns
         * of the 23422 a level 85 paladin has (585.55), as the retail 4.3.4 sniff shows them. The line reads his base
         * mana at the act and computes each wanted tick from it as a local helper quoting the text.
         *
         * `judgementsOfTheBold`: `bold=<the holder's spell, none>,tick=<the first amount>/<the second>x<the ticks of step 0, none>,
         * refresh=<phase when the tick that was due stays due after the third Judgement, reset when it does not,
         * none for no holder>/<the ticks that follow the due one: the holder's time left less the time to its next
         * tick, over the 1000 ms period>`. OK at `bold=89906,tick=585/586x10,refresh=phase/10`: every Judgement gives
         * him 89906, whose ten ticks are 585 or 586 mana each, and a Judgement while it runs keeps the due tick and the full ten
         * ticks after it. At the W3 master nothing casts 89906: `bold=none,tick=none,refresh=none` (BUG). INVALID when
         * the stage did not teach 89901, a Judgement did not deal its judgement, or the first holder did not run out.
         */
        class PaladinJudgementsOfTheBold : public PaladinSealScenario
        {
        public:
            PaladinJudgementsOfTheBold()
                : PaladinSealScenario("paladin-judgements-of-the-bold", 2068, "judgementsOfTheBold") {}

        protected:
            /// Judgement: his stage teaches it. The tree teaches Judgements of the Bold with its first talent.
            std::vector<uint32> KitSpells() const override { return { kJudgement }; }

            /// The path's ranks: the first is a tier-0 talent, which names Retribution his primary tree.
            std::vector<std::pair<uint32, uint32> > Talents() const override { return PaladinTalents(RetPath()); }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps;
                steps.push_back(Wait(kFirstMs));
                steps.push_back(Wait(kSecondMs));
                steps.push_back(Wait(kThirdMs));
                steps.push_back(Wait(kEndMs));
                return steps;
            }

            std::vector<SpellPrint> Prints() const override { return JudgementsOfTheBoldPrints(); }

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
                if (k == kFirstStep)
                {
                    reads["bold"] = Holds(p, kJudgementsOfTheBold);
                    reads["base"] = int64(p->GetCreateMana());
                    reads["sealed"] = EnterSeal(*p, kSealOfTruth) ? 1 : 0;
                }
                else if (k == kSecondStep)
                {
                    reads["gone"] = p->Auras().HasAura(kBoldMana) ? 0 : 1;
                }
                else
                {
                    ReadHolder(*p, reads, "before");
                }
                Judge(*p, *camel, k, reads);
                ReadHolder(*p, reads, "after");
                m_rec.Note("step " + U(k + 1) + ": the holder of " + U(kBoldMana) +
                           (reads["after.held"] ? " is on him" : " is not on him"));
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " +
                           U(uint32(kSteps)) + ")";
                }
                if (Kept(st, kFirstStep, "bold") != 1 || Kept(st, kFirstStep, "sealed") != 1)
                {
                    return "INVALID(the stage did not teach Judgements of the Bold (" + U(kJudgementsOfTheBold) +
                           ") or Seal of Truth did not hold)";
                }
                for (uint32 k : { kFirstStep, kSecondStep, kThirdStep })
                {
                    if (HitAmounts(k, kTruthJudgement).empty())
                    {
                        return "INVALID(the Judgement of step " + U(k + 1) + " dealt no Judgement of Truth)";
                    }
                }
                if (Kept(st, kSecondStep, "gone") != 1)
                {
                    return "INVALID(the first holder of " + U(kBoldMana) + " had not run out by step 2)";
                }

                // the first Judgement's ticks, each against the tick the text gives
                int64 const base = Kept(st, kFirstStep, "base");
                std::vector<uint32> const ticks = TickAmounts(kFirstStep, kBoldMana);
                bool exact = !ticks.empty();
                for (std::size_t i = 0; i < ticks.size(); ++i)
                {
                    exact = exact && int64(ticks[i]) == BoldTick(base, int64(i) + 1);
                }
                std::string const tickText = ticks.empty() ? std::string("none")
                                                           : U(ticks[0]) + "/" + U(ticks.size() > 1 ? ticks[1] : 0) + "x" +
                                                                 U(uint32(ticks.size()));

                // the third Judgement's refresh: the due tick kept, the whole duration after it
                bool const held = Kept(st, kThirdStep, "before.held") == 1 && Kept(st, kThirdStep, "after.held") == 1;
                int64 const dueBefore = Kept(st, kThirdStep, "before.due");
                int64 const dueAfter = Kept(st, kThirdStep, "after.due");
                int64 const left = Kept(st, kThirdStep, "after.left");
                bool const between = dueBefore > 0 && dueBefore < kPeriodMs;
                bool const phase = held && between && dueAfter == dueBefore;
                int64 const following = held ? (left - dueAfter) / kPeriodMs : 0;
                std::string refresh = "none";
                if (Kept(st, kThirdStep, "after.held") == 1)
                {
                    refresh = std::string(phase ? "phase" : "reset") + "/" + std::to_string(following);
                }

                std::string const bold = Kept(st, kFirstStep, "after.held") == 1 ? U(kBoldMana) : std::string("none");
                std::string const value = "bold=" + bold + ",tick=" + tickText + ",refresh=" + refresh;
                bool const ok = bold == U(kBoldMana) && exact && ticks.size() == kTicks && phase &&
                                following == int64(kTicks);
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "every Judgement gives him 89906, whose ten ticks are a tenth of 25 percent of his base mana "
                       "each (" + std::to_string(BoldTick(base, 1)) + " first, of the " + std::to_string(base) +
                       " he has), and a Judgement while it runs keeps the tick that was due and the full ten ticks "
                       "after it)";
            }

        private:
            /// What the aura holder of 89906 on him reads under `name`: `held` (1 when it stands), `due` (the time to
            /// its next tick, ms), `left` (the time it has left, ms) and `amount` (the first aura's amount). Zeros and
            /// -1 for no holder.
            static void ReadHolder(Player& p, std::map<std::string, int64>& reads, std::string const& name)
            {
                SpellAuraHolder const* holder = p.Auras().GetSpellAuraHolder(kBoldMana);
                Aura const* tick = holder ? holder->GetAuraByEffectIndex(EFFECT_INDEX_0) : NULL;
                reads[name + ".held"] = holder ? 1 : 0;
                reads[name + ".due"] = tick ? int64(tick->GetPeriodicTimer()) : -1;
                reads[name + ".left"] = holder ? int64(holder->GetAuraDuration()) : -1;
                reads[name + ".amount"] = holder ? int64(FirstAmount(p, kBoldMana)) : -1;
            }

            /// One Judgement at the Camel as the cast handler makes it: its health full, combat held, Judgement made
            /// ready and his mana full, every roll of the cast and of what it starts a plain hit, his own attack
            /// stopped after it and his mana set to kManaAfter.
            void Judge(Player& p, Creature& camel, uint32 k, std::map<std::string, int64>& reads)
            {
                camel.SetHealth(camel.GetMaxHealth());
                HoldInCombat(p, camel);
                ReadyCast(p, kJudgement);
                ArmSealRolls(p);
                reads["cast"] = CastAsHandler(&p, kJudgement, &camel, uint8(k + 1)) ? 1 : 0;
                p.Combat().AttackStop();
                SetMana(p, kManaAfter);
            }

            /// The mana tick number `tick` (the first is 1) gives from his base mana: what 25 percent over 10 ticks has
            /// reached by it in whole mana less what it had reached before it (89906's text "Gain $s1% of your base mana
            /// over $d": base points 25, 10 s at 1000 ms).
            static int64 BoldTick(int64 baseMana, int64 tick)
            {
                return baseMana * 25 * tick / 1000 - baseMana * 25 * (tick - 1) / 1000;
            }

            /// Judgement of Truth, the judgement of Seal of Truth.
            static constexpr uint32 kTruthJudgement = 31804;
            /// Judgements of the Bold, the passive the tree teaches, and the mana aura it gives.
            static constexpr uint32 kJudgementsOfTheBold = 89901;
            static constexpr uint32 kBoldMana = 89906;
            /// The ticks of 89906 (10 s at 1000 ms) and the period in ms.
            static constexpr size_t kTicks = 10;
            static constexpr int64 kPeriodMs = 1000;
            /// His mana after a cast, so that the ticks have room to land in.
            static constexpr uint32 kManaAfter = 5000;
            /// The steps: the first Judgement and its ten ticks, the second and four ticks, the third (the refresh)
            /// and the rest of the aura, the end.
            static constexpr uint32 kFirstMs = 11000;
            static constexpr uint32 kSecondMs = 4500;
            static constexpr uint32 kThirdMs = 11500;
            static constexpr uint32 kEndMs = 1000;
            static constexpr uint32 kFirstStep = 0;
            static constexpr uint32 kSecondStep = 1;
            static constexpr uint32 kThirdStep = 2;
            static constexpr uint32 kEndStep = 3;
            static constexpr size_t kSteps = 4;
        };
    }

    void RegisterPaladinJudgementsOfTheBoldScenarios(Runner& r)
    {
        r.Register(new PaladinJudgementsOfTheBold());
    }
}
