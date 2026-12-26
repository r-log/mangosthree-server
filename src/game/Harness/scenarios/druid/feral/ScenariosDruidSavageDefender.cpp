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
#include "data/dbc/DBCStores.h"
#include "spells/data/SpellMgr.h"

#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosDruidSavageDefender.cpp
 * @brief The Feral bear's mastery on Savage Defense's shield (2510) and tier 13's two pieces on its chance (2511).
 */

namespace Harness
{
    namespace
    {
        /**
         * S2510 `druid-savage-defender`: a level 85 druid with no talents in Bear Form who knows Savage Defense
         * (62600), attack power brought to 10000, the mastery Savage Defender (77494) on him and 8 mastery points.
         * `absorb`: the shield of one forced critical swing given to his procs by call; `without`: the same with the
         * mastery taken off.
         *
         * OK at `absorb=4620,without=3500`: 4% more for each mastery point. BUG on the old code by `absorb=3500`.
         */
        class DruidSavageDefender : public DruidProofScenario
        {
        public:
            DruidSavageDefender() : DruidProofScenario("druid-savage-defender", 2510, "druidSavageDefender") {}

        protected:
            std::vector<uint32> KitSpells() const override { return { kBear, kPassive }; }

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
// 62600: 49 fields, fnv aac7453c
{ 62600, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBasePoints", 35 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 62606 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 50 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 62606: 26 fields, fnv a6ab2e09
{ 62606, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 69 }, { "eff0.EffectBasePoints", 35 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 77494: 49 fields, fnv 558c7d32
{ 77494, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBonusCoefficient", 1082130432 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 2 }, { "eff0.EffectSpellClassMask.Flags", 33554432 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 400 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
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
                PutAura(p, kMastery);
                reads["mastery"] = Holds(p, kMastery);
                p->SetFloatValue(PLAYER_MASTERY, 8.0f);
                reads["absorb"] = ForcedShield(*p, *camel);
                p->Auras().RemoveAurasDueToSpell(kMastery);
                reads["without"] = ForcedShield(*p, *camel);
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, 1))
                {
                    return "BUG(the step did not run)";
                }
                if (Kept(st, 0, "bear") != 1 || Kept(st, 0, "mastery") != 1)
                {
                    return "INVALID(the form, the staged attack power or the mastery did not hold)";
                }
                std::string const value = "absorb=" + std::to_string(Kept(st, 0, "absorb")) +
                                          ",without=" + std::to_string(Kept(st, 0, "without"));
                bool const ok = value == "absorb=4620,without=3500";
                return value + (ok ? "(OK: " : "(BUG: ") + "the mastery raises the shield by 4% a point)";
            }

        private:
            static constexpr uint32 kPassive = 62600;
            static constexpr uint32 kShield = 62606;
            static constexpr uint32 kMastery = 77494;
            static constexpr int32 kPower = 10000;
            static constexpr uint32 kDamage = 100;
            static constexpr uint32 kActMs = 1500;

            /// The shield of one critical melee swing of his at the Camel, the passive's roll forced to land, any held
            /// shield removed first; -1 when none is raised.
            static int64 ForcedShield(Player& p, Creature& camel)
            {
                p.Auras().RemoveAurasDueToSpell(kShield);
                DropForcedProcs();
                ForceProc(p, kPassive, true);
                p.Auras().ProcDamageAndSpell(&camel, PROC_FLAG_SUCCESSFUL_MELEE_HIT, PROC_FLAG_NONE,
                                             PROC_EX_CRITICAL_HIT, kDamage, BASE_ATTACK);
                DropForcedProcs();
                return AmountOf(p, kShield, EFFECT_INDEX_0);
            }
        };

        /**
         * S2511 `druid-savage-defense-set`: a level 85 druid with no talents in Bear Form who knows Savage Defense
         * (62600), with tier 13's two pieces (105725) and Pulverize's buff (80951) put on him. Critical strikes are
         * given to his procs by call, the held shield removed before each. `mangle`: of 200 Mangles (Bear), the shields
         * raised; `nobuff`: the same with the buff off; `swing`: of 200 white swings with both on; `noset`: of 200
         * Mangles with the buff on and the set's aura taken off (`half` for 75 to 125, `all` for 200, else the number).
         *
         * OK at `mangle=all,nobuff=half,swing=half,noset=half`: the set makes only a Mangle under Pulverize sure. BUG
         * on the old code by `mangle=half`. Reads the world database: an old server on a world whose row holds no
         * chance would read `all` four times.
         */
        class DruidSavageDefenseSet : public DruidProofScenario
        {
        public:
            DruidSavageDefenseSet()
                : DruidProofScenario("druid-savage-defense-set", 2511, "druidSavageDefenseSet") {}

        protected:
            std::vector<uint32> KitSpells() const override { return { kBear, kPassive }; }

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
// 62600: 49 fields, fnv aac7453c
{ 62600, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBasePoints", 35 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 62606 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 50 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 62606: 26 fields, fnv a6ab2e09
{ 62606, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 69 }, { "eff0.EffectBasePoints", 35 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 105725: 49 fields, fnv bc4cbd9a
{ 105725, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 12 }, { "eff0.EffectSpellClassMask.Flags", 2097168 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 3 }, { "eff1.EffectBasePoints", 60 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 80951: 26 fields, fnv eba489d8
{ 80951, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 290 }, { "eff0.EffectBasePoints", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 7 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 33878: 72 fields, fnv 86178738
{ 33878, { { "eff0.present", 1 }, { "eff0.Effect", 58 }, { "eff0.EffectBasePoints", 75 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 255 }, { "eff1.EffectBasePoints", 30 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 15 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 31 }, { "eff2.EffectBasePoints", 50 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectRealPointsPerLevel", 1073741824 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
                });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (!Mark(st, k, atRead) || atRead || !p || !camel)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                SpellEntry const* mangle = sSpellStore.LookupEntry(kMangle);
                reads["bear"] = EnterForm(*p, kBear) && mangle ? 1 : 0;
                HoldInCombat(*p, *camel);
                PutAura(p, kSet);
                PutAura(p, kPulverize);
                reads["set"] = Holds(p, kSet);
                reads["buff"] = Holds(p, kPulverize);
                reads["mangle"] = Shields(*p, *camel, mangle);
                p->Auras().RemoveAurasDueToSpell(kPulverize);
                reads["nobuff"] = Shields(*p, *camel, mangle);
                PutAura(p, kPulverize);
                reads["again"] = Holds(p, kPulverize);
                reads["swing"] = Shields(*p, *camel, NULL);
                p->Auras().RemoveAurasDueToSpell(kSet);
                reads["unset"] = !Holds(p, kSet) && Holds(p, kPulverize) ? 1 : 0;
                reads["noset"] = Shields(*p, *camel, mangle);
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, 1))
                {
                    return "BUG(the step did not run)";
                }
                if (Kept(st, 0, "bear") != 1 || Kept(st, 0, "set") != 1 || Kept(st, 0, "buff") != 1 ||
                    Kept(st, 0, "again") != 1 || Kept(st, 0, "unset") != 1)
                {
                    return "INVALID(the form, the set's aura or the buff did not hold)";
                }
                std::string const value = "mangle=" + Share(Kept(st, 0, "mangle")) +
                                          ",nobuff=" + Share(Kept(st, 0, "nobuff")) +
                                          ",swing=" + Share(Kept(st, 0, "swing")) +
                                          ",noset=" + Share(Kept(st, 0, "noset"));
                bool const ok = value == "mangle=all,nobuff=half,swing=half,noset=half";
                return value + (ok ? "(OK: " : "(BUG: ") + "only a critical Mangle under Pulverize is sure)";
            }

        private:
            static constexpr uint32 kPassive = 62600;
            static constexpr uint32 kShield = 62606;
            static constexpr uint32 kSet = 105725;
            static constexpr uint32 kPulverize = 80951;
            static constexpr uint32 kMangle = 33878;
            static constexpr uint32 kStrikes = 200;
            static constexpr uint32 kDamage = 100;
            static constexpr uint32 kActMs = 1500;

            static std::string Share(int64 raised)
            {
                return raised >= 75 && raised <= 125 ? std::string("half") : raised == kStrikes ? std::string("all") :
                       std::to_string(raised);
            }

            /// The shields 200 critical strikes raise, the held one removed before each: hits of `spell`, white swings
            /// when it is NULL.
            static int64 Shields(Player& p, Creature& camel, SpellEntry const* spell)
            {
                DropForcedProcs();
                uint32 const flag = spell ? PROC_FLAG_SUCCESSFUL_MELEE_SPELL_HIT : PROC_FLAG_SUCCESSFUL_MELEE_HIT;
                int64 raised = 0;
                for (uint32 n = 0; n < kStrikes; ++n)
                {
                    p.Auras().RemoveAurasDueToSpell(kShield);
                    p.Auras().ProcDamageAndSpell(&camel, flag, PROC_FLAG_NONE, PROC_EX_CRITICAL_HIT, kDamage,
                                                 BASE_ATTACK, spell);
                    raised += Holds(&p, kShield);
                }
                return raised;
            }
        };
    }

    void RegisterDruidSavageDefenderScenarios(Runner& r)
    {
        r.Register(new DruidSavageDefender());
        r.Register(new DruidSavageDefenseSet());
    }
}
