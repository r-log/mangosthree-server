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

#include "Harness/scenarios/shaman/ShamanScenarioHelpers.h"
#include "data/world/ObjectMgr.h"

#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosShamanElementalOath.cpp
 * @brief Elemental Oath (1682): the damage Clearcasting adds to his Fire, Frost and Nature spells, by the rank he holds.
 */

namespace Harness
{
    using namespace ShamanScenarios;

    namespace
    {
        /// The fingerprints of Lightning Bolt (403), Elemental Focus (16164), Clearcasting (16246), Elemental Oath (51466,
        /// 51470), Precision (13843) and the overload mastery (77222) the Elemental stage's first talent teaches, as
        /// prints.py writes them from the client data.
        std::vector<SpellPrint> const& ElementalOathPrints()
        {
            static std::vector<SpellPrint> const prints =
            {
                // 403: 26 fields, fnv f4bb39fb
                { 403, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 12 }, { "eff0.EffectBonusCoefficient", 1060554932 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 3 }, { "eff0.EffectRealPointsPerLevel", 1053609165 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 16164: 26 fields, fnv 51cf3a5a
                { 16164, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 16246 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 16246: 72 fields, fnv 26f18ed3
                { 16246, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", -40 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 14 }, { "eff0.EffectSpellClassMask.Flags", 21992783741379 }, { "eff0.EffectSpellClassMask.Flags2", 1639440 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 79 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 28 }, { "eff1.EffectSpellClassMask.Flags", 26459415511043 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 108 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectSpellClassMask.Flags2", 524288 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
                // 51466: 49 fields, fnv e5f13752
                { 51466, { { "eff0.present", 1 }, { "eff0.Effect", 65 }, { "eff0.EffectAura", 290 }, { "eff0.EffectBasePoints", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 23 }, { "eff0.EffectRadiusIndex_0", 12 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 5 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 2099200 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 51470: 49 fields, fnv e1358f5d
                { 51470, { { "eff0.present", 1 }, { "eff0.Effect", 65 }, { "eff0.EffectAura", 290 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 12 }, { "eff0.EffectSpellClassMask.Flags", 70368744177664 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 10 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 2099200 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 13843: 49 fields, fnv c66a1548
                { 13843, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 54 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 55 }, { "eff1.EffectBasePoints", 6 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 77222: 49 fields, fnv ee333e33
                { 77222, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBonusCoefficient", 1073741824 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 18 }, { "eff0.EffectSpellClassMask.Flags2", 32768 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 200 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
            };
            return prints;
        }

        /**
         * S1682 `shaman-elemental-oath`: a level 85 dwarf shaman at 3000 spell power with one point in the Elemental tree,
         * Elemental Focus (16164) and Precision (13843), and a Camel ten yards ahead. Elemental Oath's rank 2 (51470), then rank
         * 1 (51466), then neither are put on him by call with him as the caster (lesson 22; each is the raid aura of its
         * rank, which holds its caster). For each, Clearcasting is taken off him and a bolt with a certain crit gives it again,
         * so that its aura amounts are made for the rank held; then a bolt with no crit, cast under the Clearcasting, is the
         * hit judged. Each act is his triggered Lightning Bolt (403) at the Camel, his mana at its maximum and the Camel's
         * health set to its maximum first; what an act did is read in the act of the step after it (each step lasts 1.5 s).
         * Steps:
         *  1. Oath rank 2 on him; Clearcasting off; a bolt, certain crit;
         *  2. Clearcasting's effect 1 and effect 2 amounts read; a bolt, no crit (the rank-2 hit);
         *  3. Oath rank 2 off, rank 1 on; Clearcasting off; a bolt, certain crit;
         *  4. the amounts read; a bolt, no crit (the rank-1 hit);
         *  5. Oath rank 1 off; Clearcasting off; a bolt, certain crit;
         *  6. the amounts read; a bolt, no crit (the hit with no Oath);
         *  7. the last step, which only reads.
         *
         * `oath`: `oath2=<effect 1 amount>/<effect 2 amount>,oath1=<...>,none=<...>`. OK at `oath2=10/10,oath1=5/5,none=0/0`, each
         * hit a non-crit hit that landed, and the rank-2 and rank-1 hits in proportion to the none hit. A hit is the damage
         * log's damage, absorbed and resisted together. The proportion is judged from the client's numbers alone: a bolt is
         * the scaled base (Lightning Bolt 403: coefficient 0.767 of the level's 1004.4879, a variance of 0.133, so the base
         * lies within 6.65 percent of its middle) and 0.714 of his spell power, 3000; every other done modifier is the
         * same for the three hits and cancels, so a hit of the Oath's percent p is between (1 + p/100) over the spread and
         * (1 + p/100) times the spread of the none hit, the spread being (the top of the base plus the spell power) over (the
         * bottom of the base plus it), 1.036. The master has the Oath's effects at 0: BUG at `oath2=0/0,oath1=0/0,none=0/0`.
         */
        class ShamanElementalOath : public ElementalProofScenario
        {
        public:
            ShamanElementalOath() : ElementalProofScenario("shaman-elemental-oath", 1682, "oath") {}

        protected:
            void AfterStage(Player& p) override
            {
                ElementalProofScenario::AfterStage(p);
                PutAura(&p, kElementalFocusAura, &p);
                m_rec.Note(U(kElementalFocusAura) + " put on him with him as its caster: " + HolderOf(&p, kElementalFocusAura));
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

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = PrintsFor({});
                prints.insert(prints.end(), ElementalOathPrints().begin(), ElementalOathPrints().end());
                return prints;
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (atRead)
                {
                    reads["read"] = 1;
                    return;
                }
                reads["ran"] = 1;
                // What the step before did: Clearcasting's two damage effects, as they stand at this moment.
                reads["effect1"] = AmountOf(p, kClearcastingAura, EFFECT_INDEX_1);
                reads["effect2"] = AmountOf(p, kClearcastingAura, EFFECT_INDEX_2);
                reads["charges"] = ElementalChargesOf(p, kClearcastingAura);
                m_rec.Note("Clearcasting's effect 1 amount " + std::to_string(reads["effect1"]) + ", effect 2 amount " + std::to_string(reads["effect2"]) +
                           " (-9999 for none), " + std::to_string(reads["charges"]) + " charges");
                if (k == kLastStep)
                {
                    return;
                }
                PutPrecision(*p);
                p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA));
                camel->SetHealth(camel->GetMaxHealth());
                if (k == 0)
                {
                    PutAura(p, kOathRankTwo, p);
                }
                else if (k == 2)
                {
                    p->Auras().RemoveAurasDueToSpell(kOathRankTwo);
                    PutAura(p, kOathRankOne, p);
                }
                else if (k == 4)
                {
                    p->Auras().RemoveAurasDueToSpell(kOathRankOne);
                }
                bool const giving = k % 2 == 0;
                if (giving)
                {
                    p->Auras().RemoveAurasDueToSpell(kClearcastingAura);
                    m_rec.Note(std::string("his Oath: rank 2 ") + (p->Auras().HasAura(kOathRankTwo) ? "held" : "not held") + ", rank 1 " +
                               (p->Auras().HasAura(kOathRankOne) ? "held" : "not held") + "; Clearcasting taken off");
                }
                SetCrit(*p, giving);
                p->Casting().RemoveSpellCooldown(kLightningBolt, true);
                m_rec.Note(std::string("he casts a bolt at the Camel, triggered, ") + (giving ? "with a certain crit" : "with no crit"));
                p->CastSpell(camel, kLightningBolt, true);
            }

            std::string Own(St const& st) const override
            {
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(uint32(kSteps)) + ")";
                }
                // The amounts of Clearcasting's effects 1 and 2 as the step after each crit bolt read them.
                int64 const two1 = Kept(st, 1, "effect1"), two2 = Kept(st, 1, "effect2");
                int64 const one1 = Kept(st, 3, "effect1"), one2 = Kept(st, 3, "effect2");
                int64 const none1 = Kept(st, 5, "effect1"), none2 = Kept(st, 5, "effect2");
                int64 const hitTwo = PlainHit(st, 1);
                int64 const hitOne = PlainHit(st, 3);
                int64 const hitNone = PlainHit(st, 5);
                bool const amounts = two1 == 10 && two2 == 10 && one1 == 5 && one2 == 5 && none1 == 0 && none2 == 0;
                bool const landed = hitTwo > 0 && hitOne > 0 && hitNone > 0;
                bool const proportion = landed && InProportion(hitTwo, hitNone, 10) && InProportion(hitOne, hitNone, 5) &&
                                        InProportion(hitNone, hitNone, 0);
                bool const ok = amounts && landed && proportion;
                std::string const line = "oath2=" + std::to_string(two1) + "/" + std::to_string(two2) + ",oath1=" + std::to_string(one1) + "/" +
                                         std::to_string(one2) + ",none=" + std::to_string(none1) + "/" + std::to_string(none2);
                std::string const detail =
                    std::string("Elemental Oath (51466: 5 percent, 51470: 10 percent) fills Clearcasting's effect 1 (his Fire, Frost and Nature damage done) and "
                    "effect 2 (Earthquake's) while it stands, 0 without the talent (") + (amounts ? "as wanted" : "not as wanted") + "); the hits of a "
                    "non-crit bolt cast under the Clearcasting, with the rank 2 " + std::to_string(hitTwo) + ", the rank 1 " + std::to_string(hitOne) +
                    " and no Oath " + std::to_string(hitNone) + " (each landed: " + (landed ? "yes" : "no") + "), stand in the proportion 1.10 : 1.05 : 1 "
                    "within the bolt's own spread of " + std::to_string(kSpreadThousandths) + " thousandths: " + (proportion ? "yes" : "no");
                return line + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// The total (damage, absorbed and resisted) of the one non-crit bolt log in step k's windows; -1 when there is none or it crit.
            int64 PlainHit(St const& /*st*/, uint32 k) const
            {
                std::vector<HitLog> const logs = HitLogsOf(k, kLightningBolt);
                if (logs.size() != 1 || logs[0].crit)
                {
                    return -1;
                }
                return int64(logs[0].damage) + int64(logs[0].absorbed) + int64(logs[0].resisted);
            }

            /// Whether `hit` is `percent` over `reference` within the bolt's spread: between (100 + percent) / 100 over the spread and
            /// (100 + percent) / 100 times it, as the class comment gives.
            static bool InProportion(int64 hit, int64 reference, int64 percent)
            {
                // hit * 100 * 1000 >= reference * (100 + percent) * 1000 * 1000 / (1000 + spread), and the other side.
                int64 const scaled = reference * (100 + percent);
                int64 const low = scaled * 1000 / (1000 + kSpreadThousandths);
                int64 const high = scaled * (1000 + kSpreadThousandths) / 1000;
                return hit * 100 >= low && hit * 100 <= high;
            }

            /// The bolt's spread: its base's range (0.767 x 1004.4879, within 6.65 percent of it) and 0.714 x 3000 spell power
            /// give a top over a bottom of (770.4 x 1.0665 + 2142) / (770.4 x 0.9335 + 2142) = 2963.6 / 2861.2, 1.0358; kept as
            /// thousandths with one more for the integers.
            static constexpr int64 kSpreadThousandths = 37;
            static constexpr uint32 kStepMs = 1500;
            static constexpr uint32 kLastStep = 6;
            static constexpr uint32 kSteps = 7;
        };
    }

    void RegisterShamanElementalOathScenarios(Runner& r)
    {
        r.Register(new ShamanElementalOath());
    }
}
