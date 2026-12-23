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

#include "Harness/StagedCasterScenario.h"
#include "Harness/scenarios/priest/PriestScenarioHelpers.h"

#include <map>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosPriestImprovedMindBlast.cpp
 * @brief The Shadow priest's Improved Mind Blast scenario, order 1523: the Mind Trauma his Mind Blast casts at its
 * target in Shadowform, certain at the third rank, and none once the talent is gone.
 */

namespace Harness
{
    using namespace PriestScenarios;

    namespace
    {
        /**
         * S1523 `priest-shadow-improved-mind-blast`: Improved Mind Blast (15273, 15312, 15313) gives his Mind Blast
         * (8092), while he is in Shadowform, the chance of its rank's effect 1 (33, 66, 100) to cast Mind Trauma (48301)
         * at its target before the damage. Staged: a level 85 human priest with Darkness 1 (talent 9032) as his first
         * talent, which makes Shadow his primary tree and teaches its mastery; Mind Blast learned; the Camel ten yards
         * ahead. Right after he is staged Shadowform (15473) and rank 3 of the talent (15313, 100%) are put on him as the
         * GM aura command puts them, with him as their caster. Precision is put on him before each cast, his spell crit
         * is held at -kCritAuraPoints. Steps:
         *  1. Mind Blast at the Camel, read kReadMs later: his form, rank and the rank's effect 1 read when it starts,
         *     the Camel's holder of his 48301 and the damage logs of 8092 read at the read;
         *  2. a wait: the talent's rank taken off him and Mind Trauma off the Camel, by call;
         *  3. Mind Blast again, its cooldown taken off him by call first, read as step 1 is.
         *
         * `improvedMindBlast`: `trauma=<the Camel's holder of his 48301 at step 1's read>/<at step 3's read>`, 1 or 0.
         * OK when he holds Shadowform and the rank 15313 when step 1 starts, the rank's effect 1 is 100, each Mind Blast
         * dealt one damage log of 8092 on the Camel, the Camel holds 48301 at step 1's read and none at step 3's, and
         * he holds no rank at step 3's read.
         */
        class PriestImprovedMindBlast : public PriestShadowSpellsScenario
        {
        public:
            PriestImprovedMindBlast()
                : PriestShadowSpellsScenario("priest-shadow-improved-mind-blast", 1523, "improvedMindBlast") {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override { return { { kDarkness, 0 } }; }
            std::vector<uint32> Spells() const override { return { kMindBlast }; }
            uint32 CastReadMs() const override { return kReadMs; }

            void AfterStage(Player& p) override
            {
                PutAura(&p, kShadowform, &p);
                PutAura(&p, kRankThree, &p);
            }

            std::vector<Step> Steps() const override
            {
                Step first = Cast(kMindBlast, false);
                first.everyMs = kBlastEveryMs;
                Step second = Cast(kMindBlast, false);
                second.clearCooldown = true;
                second.everyMs = kBlastEveryMs;
                return { first, Wait(kBetweenMs), second };
            }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = CommonPrints();
                std::vector<SpellPrint> own = {
                    // 8092: 26 fields, fnv cbaf368b
                    { 8092, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1066225631 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 15313: 49 fields, fnv 44934c44
                    { 15313, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", -1500 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 11 }, { "eff0.EffectSpellClassMask.Flags", 8192 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 3 }, { "eff1.EffectBasePoints", 100 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 15473: 72 fields, fnv a3081c6d
                    { 15473, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 36 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 28 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 79 }, { "eff1.EffectBasePoints", 15 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 32 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 87 }, { "eff2.EffectBasePoints", -15 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 127 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
                    // 48301: 26 fields, fnv 441e3930
                    { 48301, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 118 }, { "eff0.EffectBasePoints", -10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                };
                prints.insert(prints.end(), own.begin(), own.end());
                return prints;
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* target) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                const uint64 self = p->GetObjectGuid().GetRawValue();
                if (!atRead && k == kFirst)
                {
                    reads["form"] = p->GetShapeshiftForm() == FORM_SHADOW ? 1 : 0;
                    reads["rank"] = p->Auras().GetSpellAuraHolder(kRankThree) ? 1 : 0;
                    reads["chance"] = DataValue(kRankThree, EFFECT_INDEX_1);
                    m_rec.Note("his form " + U(uint32(p->GetShapeshiftForm())) + " (Shadowform is " + U(uint32(FORM_SHADOW)) +
                               "), his " + U(kShadowform) + ": " + HolderOf(p, kShadowform) + ", his " + U(kRankThree) +
                               ": " + HolderOf(p, kRankThree) + ", the rank's effect 1 " + Shown(reads["chance"]) +
                               "; the Camel's " + U(kMindTrauma) + ": " + HolderOf(target, kMindTrauma));
                }
                else if (!atRead && k == kBetween)
                {
                    reads["traumaWas"] = target->Auras().GetSpellAuraHolder(kMindTrauma, p->GetObjectGuid()) ? 1 : 0;
                    p->Auras().RemoveAurasDueToSpell(kRankThree);
                    target->Auras().RemoveAurasDueToSpell(kMindTrauma);
                    reads["rankNow"] = p->Auras().GetSpellAuraHolder(kRankThree) ? 1 : 0;
                    reads["traumaNow"] = target->Auras().GetSpellAuraHolder(kMindTrauma) ? 1 : 0;
                    m_rec.Note("his " + U(kRankThree) + " taken off him: " + HolderOf(p, kRankThree) + "; the Camel's " +
                               U(kMindTrauma) + " (his, before it was taken off: " + Shown(reads["traumaWas"]) + "): " +
                               HolderOf(target, kMindTrauma));
                }
                else if (atRead && (k == kFirst || k == kSecond))
                {
                    reads["trauma"] = target->Auras().GetSpellAuraHolder(kMindTrauma, p->GetObjectGuid()) ? 1 : 0;
                    reads["rankHeld"] = p->Auras().GetSpellAuraHolder(kRankThree) ? 1 : 0;
                    reads["blasts"] = int64(HitLogsOf(k, kMindBlast, self).size());
                    m_rec.Note("the Camel's " + U(kMindTrauma) + ": " + HolderOf(target, kMindTrauma) + " (his: " +
                               Shown(reads["trauma"]) + "), his " + U(kRankThree) + ": " + HolderOf(p, kRankThree) + "; " +
                               Shown(reads["blasts"]) + " damage log(s) of " + U(kMindBlast) + " on the Camel");
                }
            }

            std::string Own(St const& st) const override
            {
                if (st.steps.size() != kSteps)
                {
                    return "BUG(" + U(st.steps.size()) + " steps, " + U(uint32(kSteps)) + " wanted)";
                }
                const int64 first = Kept(st, kFirst, "trauma");
                const int64 second = Kept(st, kSecond, "trauma");
                const bool ok = Kept(st, kFirst, "form") == 1 && Kept(st, kFirst, "rank") == 1 &&
                                Kept(st, kFirst, "chance") == 100 && Kept(st, kFirst, "blasts") == 1 &&
                                Kept(st, kSecond, "blasts") == 1 && first == 1 && second == 0 &&
                                Kept(st, kBetween, "rankNow") == 0 && Kept(st, kBetween, "traumaNow") == 0 &&
                                Kept(st, kSecond, "rankHeld") == 0;
                const std::string value = "trauma=" + Shown(first) + "/" + Shown(second);
                const std::string detail =
                    "wanted him in Shadowform with rank " + U(kRankThree) + " (effect 1 " + Shown(Kept(st, kFirst, "chance")) +
                    ", wanted 100) at step 1, the Camel's Mind Trauma at step 1's read and none at step 3's, with the rank " +
                    "taken off him in between; " + Shown(Kept(st, kFirst, "blasts")) + "/" + Shown(Kept(st, kSecond, "blasts")) +
                    " damage logs of " + U(kMindBlast) + " (wanted 1 and 1)";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kMindBlast = 8092;
            static constexpr uint32 kRankThree = 15313;
            static constexpr uint32 kShadowform = 15473;
            static constexpr uint32 kMindTrauma = 48301;
            static constexpr uint32 kReadMs = 2000;
            static constexpr uint32 kBlastEveryMs = 2500;
            static constexpr uint32 kBetweenMs = 600;

            static constexpr uint32 kFirst = 0;
            static constexpr uint32 kBetween = 1;
            static constexpr uint32 kSecond = 2;
            static constexpr size_t kSteps = kSecond + 1;
        };
    }

    void RegisterPriestImprovedMindBlastScenarios(Runner& r)
    {
        r.Register(new PriestImprovedMindBlast());
    }
}
