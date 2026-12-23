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

#include "Harness/StagedWarlockScenario.h"
#include "Harness/scenarios/warlock/WarlockSpecProofHelpers.h"

#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosWarlockMasterSummoner.cpp
 * @brief Master Summoner's scenario, order 1434: its two ranks on the casting time and mana cost of Summon Imp.
 */

namespace Harness
{
    using namespace WarlockScenarios;

    namespace
    {
        /**
         * S1434 `warlock-master-summoner`: Master Summoner (18709 rank 1, 18710 rank 2: ADD_FLAT_MODIFIER of -500 and -1000 on
         * the casting time, misc 10, and ADD_PCT_MODIFIER of -50 and -100 on the cost, misc 14, class mask [536870912, 0, 0],
         * which names the five summons; `spell_info.py 18709 18710 688`), put on a level 85 human warlock by call with him as
         * the aura's caster (lesson 22; not taught), what his spell modifiers make of Summon Imp's (688) casting time (a base
         * of 6000 ms) and of a cost of 100 percent read through SpellModMgr::ApplySpellMod, the call the engine's own cast
         * and cost steps make. No cast. Steps, each a wait whose act is named:
         *  1. at 0.3 s: the modifiers read with no talent;
         *  2. at 0.8 s: rank 1 put on him, the modifiers read;
         *  3. at 1.3 s: rank 1 taken off, rank 2 put on him, the modifiers read.
         *
         * `mastersummoner`: `mastersummoner=time=<ms with no talent>/<rank 1>/<rank 2>,cost=<percent with no talent>/<rank 1>/<rank
         * 2>`. OK at `time=6000/5500/5000,cost=100/50/0` (issue #932 lists Master Summoner; the client's text: "Reduces the
         * casting time of your Imp, Voidwalker, Succubus, Felhunter and Felguard Summoning spells by 0.5 sec and the Mana cost
         * by 50%"; rank 2 doubles both). Units: milliseconds and percent. The master reads the same modifier rows: the line is
         * the same on both trees.
         */
        class WarlockMasterSummoner : public WarlockSpecProofScenario
        {
        public:
            WarlockMasterSummoner() : WarlockSpecProofScenario("warlock-master-summoner", 1434, "mastersummoner") {}

        protected:
            std::vector<Step> Steps() const override
            {
                return { Wait(kWaitMs), Wait(kWaitMs), Wait(kWaitMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                return StagePrints({
                    // 18709: 49 fields, fnv 2079bb8c
                    { 18709, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", -500 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 10 }, { "eff0.EffectSpellClassMask.Flags", 536870912 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectBasePoints", -50 }, { "eff1.EffectBonusCoefficient", 1065353216 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 14 }, { "eff1.EffectSpellClassMask.Flags", 536870912 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 18710: 49 fields, fnv e41e3134
                    { 18710, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", -1000 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 10 }, { "eff0.EffectSpellClassMask.Flags", 536870912 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectBasePoints", -100 }, { "eff1.EffectBonusCoefficient", 1065353216 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 14 }, { "eff1.EffectSpellClassMask.Flags", 536870912 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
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
                if (k == 1)
                {
                    PutAura(p, kRank1, p);
                }
                else if (k == 2)
                {
                    p->Auras().RemoveAurasDueToSpell(kRank1);
                    PutAura(p, kRank2, p);
                }
                reads["time"] = ModifiedBy(p, kSummonImp, SPELLMOD_CASTING_TIME, 6000.0f);
                reads["cost"] = ModifiedBy(p, kSummonImp, SPELLMOD_COST, 100.0f);
                m_rec.Note("the casting time his modifiers make of 6000 ms for Summon Imp: " + std::to_string(reads["time"]) + "; the cost of 100 percent: " + std::to_string(reads["cost"]));
            }

            std::string Own(St const& st) const override
            {
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(uint32(kSteps)) + ")";
                }
                std::string const times = std::to_string(Kept(st, 0, "time")) + "/" + std::to_string(Kept(st, 1, "time")) + "/" + std::to_string(Kept(st, 2, "time"));
                std::string const costs = std::to_string(Kept(st, 0, "cost")) + "/" + std::to_string(Kept(st, 1, "cost")) + "/" + std::to_string(Kept(st, 2, "cost"));
                bool const ok = times == "6000/5500/5000" && costs == "100/50/0";
                std::string const value = "mastersummoner=time=" + times + ",cost=" + costs;
                std::string const detail =
                    "Master Summoner (" + U(kRank1) + ", " + U(kRank2) + ") takes 500 and 1000 ms off Summon Imp's (" + U(kSummonImp) + ") 6000 ms and 50 and 100 percent off its cost";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kRank1 = 18709;
            static constexpr uint32 kRank2 = 18710;
            static constexpr uint32 kSummonImp = 688;
            static constexpr uint32 kWaitMs = 500;
            static constexpr size_t kSteps = 3;
        };
    }

    void RegisterWarlockMasterSummonerScenarios(Runner& r)
    {
        r.Register(new WarlockMasterSummoner());
    }
}
