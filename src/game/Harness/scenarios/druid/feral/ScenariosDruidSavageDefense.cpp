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

#include "Harness/scenarios/druid/DruidScenarioHelpers.h"
#include "spells/data/SpellMgr.h"

#include <cstdlib>
#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosDruidSavageDefense.cpp
 * @brief Savage Defense (2415): how often a critical strike raises the shield, in which form, and what a smaller shield
 * does to a larger one.
 */

namespace Harness
{
    namespace
    {
        /**
         * S2415 `druid-savage-defense`: a level 85 druid with no talents who knows Savage Defense (62600), attack power
         * brought to 10000. Critical melee swings are given to his procs by call (UnitAuras::ProcDamageAndSpell), the
         * held shield (62606) removed before each. `rate`: of 400 in Bear Form, the shields raised (`half` for 160 to
         * 240, `all`, `none`, else the number); `cat`: of 20 in Cat Form (`none`, `all`, else `some`); `absorb`: the
         * shield of one forced proc; `smaller`: the shield left after a forced proc at attack power 5000.
         *
         * OK at `rate=half,cat=none,absorb=3500,smaller=3500`: half of the critical strikes, Bear Form only, 35% of
         * attack power, and a smaller shield never replaces a larger rest. The script rolls the client's chance (an
         * older tree takes it from the world database's row) and `cat` comes from the client data; BUG on the old one
         * by `smaller=1750`.
         */
        class DruidSavageDefense : public DruidProofScenario
        {
        public:
            DruidSavageDefense() : DruidProofScenario("druid-savage-defense", 2415, "savageDefense") {}

        protected:
            std::vector<uint32> KitSpells() const override { return { kBear, kCat, kPassive }; }

            std::vector<Step> Steps() const override { return { Wait(kActMs) }; }

            std::vector<SpellPrint> Prints() const override
            {
                return DruidPrints({
// 5487: 72 fields, fnv 0ad8ba6e
{ 5487, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 36 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 5 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 77 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 17 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 142 }, { "eff2.EffectBasePoints", 120 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 1 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 1178: 26 fields, fnv 708e0e18
{ 1178, { { "eff0.present", 0 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 137 }, { "eff1.EffectBasePoints", 20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 2 }, { "eff1.EffectMiscValue_1", 4 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 21178: 49 fields, fnv 6307d4e3
{ 21178, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 10 }, { "eff0.EffectBasePoints", 400 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 49 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 768: 72 fields, fnv 1e7e342b
{ 768, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 36 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 77 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 17 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 23 }, { "eff2.EffectAuraPeriod", 5000 }, { "eff2.EffectBonusCoefficient", 1065353216 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 3025: 26 fields, fnv 1b2f1172
{ 3025, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 62600: 49 fields, fnv aac7453c
{ 62600, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBasePoints", 35 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 62606 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 50 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 62606: 26 fields, fnv a6ab2e09
{ 62606, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 69 }, { "eff0.EffectBasePoints", 35 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (!Mark(st, k, atRead) || atRead || !p || !camel)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                reads["bear"] = EnterForm(*p, kBear) && StageAttackPower(*p, kPower) ? 1 : 0;
                HoldInCombat(*p, *camel);
                reads["rate"] = Shields(*p, *camel, 400);
                reads["inCat"] = EnterForm(*p, kCat) ? 1 : 0;
                reads["cat"] = Shields(*p, *camel, 20);
                reads["again"] = EnterForm(*p, kBear) && StageAttackPower(*p, kPower) ? 1 : 0;
                p->Auras().RemoveAurasDueToSpell(kShield);
                ForcedStrike(*p, *camel);
                reads["absorb"] = AmountOf(*p, kShield, EFFECT_INDEX_0);
                reads["lower"] = StageAttackPower(*p, kPower / 2) ? 1 : 0;
                ForcedStrike(*p, *camel);
                reads["smaller"] = AmountOf(*p, kShield, EFFECT_INDEX_0);
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, 1))
                {
                    return "BUG(the step did not run)";
                }
                if (Kept(st, 0, "bear") != 1 || Kept(st, 0, "inCat") != 1 || Kept(st, 0, "again") != 1 ||
                    Kept(st, 0, "lower") != 1)
                {
                    return "INVALID(a form or the staged attack power did not hold)";
                }
                int64 const rate = Kept(st, 0, "rate");
                int64 const cat = Kept(st, 0, "cat");
                std::string const value =
                    "rate=" + (rate >= 160 && rate <= 240 ? std::string("half") : rate == 400 ? std::string("all") :
                               rate == 0 ? std::string("none") : std::to_string(rate)) +
                    ",cat=" + (cat == 0 ? "none" : cat == 20 ? "all" : "some") +
                    ",absorb=" + Near(Kept(st, 0, "absorb"), 3500) +
                    ",smaller=" + Near(Kept(st, 0, "smaller"), 3500);
                bool const ok = value == "rate=half,cat=none,absorb=3500,smaller=3500";
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "half of the critical strikes in Bear Form only, and a smaller shield keeps the larger rest)";
            }

        private:
            static constexpr uint32 kPassive = 62600;
            static constexpr uint32 kShield = 62606;
            static constexpr int32 kPower = 10000;
            static constexpr uint32 kDamage = 100;
            static constexpr uint32 kActMs = 1500;

            /// `value`, or `expected` when it is one point off it (a float product the engine truncates).
            static std::string Near(int64 value, int64 expected)
            {
                return std::to_string(std::llabs(value - expected) <= 1 ? expected : value);
            }

            /// One critical melee swing of his at the Camel given to the procs.
            static void Strike(Player& p, Creature& camel)
            {
                p.Auras().ProcDamageAndSpell(&camel, PROC_FLAG_SUCCESSFUL_MELEE_HIT, PROC_FLAG_NONE,
                                             PROC_EX_CRITICAL_HIT, kDamage, BASE_ATTACK);
            }

            /// The same with the passive's chance roll forced to land.
            void ForcedStrike(Player& p, Creature& camel)
            {
                DropForcedProcs();
                ForceProc(p, kPassive, true);
                Strike(p, camel);
                DropForcedProcs();
            }

            /// The shields `strikes` critical swings raise, the held one removed before each.
            static int64 Shields(Player& p, Creature& camel, uint32 strikes)
            {
                DropForcedProcs();
                int64 raised = 0;
                for (uint32 n = 0; n < strikes; ++n)
                {
                    p.Auras().RemoveAurasDueToSpell(kShield);
                    Strike(p, camel);
                    raised += Holds(&p, kShield);
                }
                return raised;
            }
        };
    }

    void RegisterDruidSavageDefenseScenarios(Runner& r)
    {
        r.Register(new DruidSavageDefense());
    }
}
