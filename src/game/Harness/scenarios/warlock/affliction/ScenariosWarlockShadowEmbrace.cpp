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
 * @file ScenariosWarlockShadowEmbrace.cpp
 * @brief Shadow Embrace's scenario, orders 1427 (three Shadow Bolts and the stacks they put on the Camel) and 1457 (Bane of Doom's tick under three stacks).
 */

namespace Harness
{
    using namespace WarlockScenarios;

    namespace
    {
        /**
         * S1427 `warlock-shadow-embrace`: Shadow Embrace's third rank (32392: PROC_TRIGGER_SPELL of 32389, a proc chance of 100 on a
         * hit of a spell: the client's class mask [2, 0, 0] names Corruption, and the world row of
         * rank 1 (32385, spell_proc_event.sql:187: A = 1, B = 262144), which the ranks share (SpellMgrProc.cpp:105-115), names Shadow
         * Bolt and Haunt; 32389 is MOD_DAMAGE_FROM_CASTER of 5 percent on
         * the Shadow damage over time for 12 s, stacking 3 times; `spell_info.py 32392 32389`), put on a level 85 human warlock by
         * call with him as its caster (lesson 22; not taught), who casts Shadow Bolt (686) at the Camel six yards ahead three
         * times, 4.5 s apart. His mana is set to its maximum and the Camel's health to its maximum before each cast. Steps,
         * each a wait whose act is named:
         *  1. at 0.3 s: the talent put on him and its chance read, then Shadow Bolt;
         *  2. at 4.8 s: the stacks and the amount of 32389 on the Camel read (after the first bolt), then Shadow Bolt;
         *  3. at 9.3 s: the same read (after the second), then Shadow Bolt;
         *  4. at 13.8 s: the same read (after the third); the step marks the end.
         *
         * `embrace`: `embrace=chance=<the effective chance>,stacks=<after bolt 1>/<2>/<3>,amount=<the effect's amount after
         * bolt 1>/<2>/<3>`. OK at `chance=100,stacks=1/2/3,amount=5/10/15`: each Shadow Bolt hit adds a stack up to three and
         * the effect holds 5 percent of the Shadow damage over time for each (issue #925's claim: "8 of 8 Haunt and Shadow Bolt
         * hits, 3 stacks"; its note "three stacks x1.38" with Haunt's 20 percent is 1.2 x 1.15). Units: percent. The master
         * reads the same rows: the line is the same on both trees. Haunt's stack is not staged here.
         */
        class WarlockShadowEmbrace : public WarlockSpecProofScenario
        {
        public:
            WarlockShadowEmbrace() : WarlockSpecProofScenario("warlock-shadow-embrace", 1427, "embrace") {}

        protected:
            std::vector<uint32> Spells() const override { return { kShadowBolt }; }

            std::vector<Step> Steps() const override
            {
                return { Wait(kRunMs), Wait(kRunMs), Wait(kRunMs), Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                return StagePrints({
                    // 686: 26 fields, fnv 6ec63164
                    { 686, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1061226021 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 32392: 26 fields, fnv cd249984
                    { 32392, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 2 }, { "eff0.EffectTriggerSpell", 32389 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 32389: 26 fields, fnv c77410c9
                    { 32389, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 271 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 32 }, { "eff0.EffectSpellClassMask.Flags", 1176821056538 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                });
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
                if (k == 0)
                {
                    PutAura(p, kTalent, p);
                    reads["chance"] = ProcChanceOf(kTalent);
                    m_rec.Note("Shadow Embrace rank 3 (" + U(kTalent) + ") put on him by call: " + HolderOf(p, kTalent) + "; its effective chance " + std::to_string(reads["chance"]));
                }
                else
                {
                    SpellAuraHolder* holder = camel->Auras().GetSpellAuraHolder(kDebuff, p->GetObjectGuid());
                    reads["stacks"] = holder ? int64(holder->GetStackAmount()) : 0;
                    reads["amount"] = AmountOf(camel, kDebuff, p->GetObjectGuid(), EFFECT_INDEX_0);
                    m_rec.Note("his Shadow Embrace (" + U(kDebuff) + ") on the Camel after bolt " + U(k) + ": " + std::to_string(reads["stacks"]) + " stacks, amount " + std::to_string(reads["amount"]));
                }
                if (k == kEnd)
                {
                    return;
                }
                camel->SetHealth(camel->GetMaxHealth());
                reads["cast"] = Cast(p, kShadowBolt, camel, k);
                m_rec.Note("he casts Shadow Bolt: cast " + U(uint32(reads["cast"])));
            }

            std::string Own(St const& st) const override
            {
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(uint32(kSteps)) + ")";
                }
                bool cast = true;
                for (uint32 k = 0; k < kEnd; ++k)
                {
                    cast = cast && Kept(st, k, "cast") == int64(kShadowBolt);
                }
                std::string const stacks = std::to_string(Kept(st, 1, "stacks")) + "/" + std::to_string(Kept(st, 2, "stacks")) + "/" + std::to_string(Kept(st, 3, "stacks"));
                std::string const amounts = std::to_string(Kept(st, 1, "amount")) + "/" + std::to_string(Kept(st, 2, "amount")) + "/" + std::to_string(Kept(st, 3, "amount"));
                bool const ok = cast && Kept(st, 0, "chance") == 100 && stacks == "1/2/3" && amounts == "5/10/15";
                std::string const value = "embrace=chance=" + std::to_string(Kept(st, 0, "chance")) + ",stacks=" + stacks + ",amount=" + amounts;
                std::string const detail =
                    "each Shadow Bolt (" + U(kShadowBolt) + ") hit adds a stack of Shadow Embrace (" + U(kDebuff) + ") up to three, 5 percent each";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kShadowBolt = 686;
            static constexpr uint32 kTalent = 32392;            ///< rank 3: a proc chance of 100, triggers 32389
            static constexpr uint32 kDebuff = 32389;            ///< 5 percent Shadow damage over time from him, 3 stacks, 12 s
            static constexpr uint32 kRunMs = 4500;
            static constexpr uint32 kEndMs = 500;
            static constexpr uint32 kEnd = 3;
            static constexpr size_t kSteps = 4;
        };

        /**
         * S1457 `warlock-bane-of-doom-embrace`: Bane of Doom (603: PERIODIC_DAMAGE every 15 s for 60 s, `spell_info.py 603`)
         * under Shadow Embrace's debuff (32389: MOD_DAMAGE_FROM_CASTER of 5 percent on Shadow damage over time, three stacks,
         * `spell_info.py 32389`; issue #925, To prove 4: "Bane of Doom under Shadow Embrace"), by a level 85 human warlock
         * (3000 spell power, no talent staged, Precision, no crit) at the Camel six yards ahead. The run is two first ticks,
         * not the 60 s: Bane of Doom's first tick comes 15 s after the cast, so each cast has 16 s. His mana is set to its
         * maximum and the Camel's health to its maximum before each cast. The debuff is put on the Camel by call (cast by him,
         * lesson 22) and raised to three stacks by call (SpellAuraHolder::ModStackAmount) and held for 20 s by call (its own 12 s would end before the tick at 15 s), the stage of the stacks being
         * Shadow Embrace's own 1427. Steps, each a wait whose act is named:
         *  1. at 0.3 s: Bane of Doom; the step lasts 16 s, which holds its first tick;
         *  2. at 16.3 s: Bane of Doom taken off, the debuff put on the Camel and raised to three stacks (stacks and amount
         *     read), Bane of Doom again; 16 s;
         *  3. at 32.3 s: the step marks the end.
         *
         * `doomembrace`: `doomembrace=ticks=<first tick with no debuff>/<with it>,count=<ticks in each step>,ratio=<the second
         * over the first, in thousandths>,embrace=<stacks>/<amount>`. OK when each step holds one tick, the debuff stands at
         * three stacks of 15 percent and the ratio lies between 1140 and 1160 thousandths: the damage over time of a Shadow
         * spell of his takes the 15 percent (1.15; with Haunt's 20 percent the issue's 1.38). Units: the tick in points of
         * damage, the ratio in thousandths, the amount in percent. A guardian that a tick of Bane of Doom may summon (20 percent
         * a tick, the same on both trees) does not change the numbers read. A ratio of 1000 is the BUG: Bane of Doom's tick does
         * not read the debuff. The master reads the same rows: the line is the same on both trees.
         */
        class WarlockBaneOfDoomEmbrace : public WarlockSpecProofScenario
        {
        public:
            WarlockBaneOfDoomEmbrace() : WarlockSpecProofScenario("warlock-bane-of-doom-embrace", 1457, "doomembrace") {}

        protected:
            std::vector<uint32> Spells() const override { return { kDoom }; }

            std::vector<Step> Steps() const override
            {
                return { Wait(kRunMs), Wait(kRunMs), Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                return StagePrints({
// 603: 49 fields, fnv 410f86f8
{ 603, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 15000 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1063339950 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 32389: 26 fields, fnv c77410c9
{ 32389, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 271 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 32 }, { "eff0.EffectSpellClassMask.Flags", 1176821056538 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                });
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
                if (k == kEnd)
                {
                    return;
                }
                if (k == 1)
                {
                    camel->Auras().RemoveAurasDueToSpell(kDoom);
                    PutAura(camel, kDebuff, p);
                    SpellAuraHolder* holder = camel->Auras().GetSpellAuraHolder(kDebuff, p->GetObjectGuid());
                    if (holder)
                    {
                        holder->ModStackAmount(2);
                    }
                    holder = camel->Auras().GetSpellAuraHolder(kDebuff, p->GetObjectGuid());
                    if (holder)
                    {
                        // The debuff lasts 12 s and Bane of Doom's first tick comes at 15 s: the box run read the debuff gone
                        // (dur 11700 -> none) before the tick, so the tick was plain. Held for the whole step by call.
                        holder->SetAuraMaxDuration(kDebuffHoldMs);
                        holder->SetAuraDuration(kDebuffHoldMs);
                    }
                    reads["stacks"] = holder ? int64(holder->GetStackAmount()) : 0;
                    reads["amount"] = AmountOf(camel, kDebuff, p->GetObjectGuid(), EFFECT_INDEX_0);
                    m_rec.Note("Bane of Doom taken off the Camel; his Shadow Embrace (" + U(kDebuff) + ") put on it by call: " + std::to_string(reads["stacks"]) +
                               " stacks, amount " + std::to_string(reads["amount"]));
                }
                camel->SetHealth(camel->GetMaxHealth());
                reads["cast"] = Cast(p, kDoom, camel, k);
                m_rec.Note("he casts Bane of Doom: cast " + U(uint32(reads["cast"])));
            }

            std::string Own(St const& st) const override
            {
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(uint32(kSteps)) + ")";
                }
                std::vector<uint32> const plain = TickAmounts(0, kDoom);
                std::vector<uint32> const with = TickAmounts(1, kDoom);
                int64 const first = plain.empty() ? 0 : int64(plain[0]);
                int64 const second = with.empty() ? 0 : int64(with[0]);
                int64 const ratio = Permille(second, first);
                int64 const stacks = Kept(st, 1, "stacks"), amount = Kept(st, 1, "amount");
                bool const ok = Kept(st, 0, "cast") == int64(kDoom) && Kept(st, 1, "cast") == int64(kDoom) && plain.size() == 1 && with.size() == 1 && first > 0 &&
                                stacks == 3 && amount == 15 && ratio >= 1140 && ratio <= 1160;
                std::string const value = "doomembrace=ticks=" + std::to_string(first) + "/" + std::to_string(second) + ",count=" + U(uint32(plain.size())) + "/" +
                                          U(uint32(with.size())) + ",ratio=" + std::to_string(ratio) + ",embrace=" + std::to_string(stacks) + "/" + std::to_string(amount);
                std::string const detail =
                    "Bane of Doom's (" + U(kDoom) + ") tick takes the 15 percent of three stacks of Shadow Embrace (" + U(kDebuff) + "): 1.15 within the whole-number rounding";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kDoom = 603;
            static constexpr uint32 kDebuff = 32389;            ///< 5 percent Shadow damage over time from him a stack, 3 stacks
            static constexpr uint32 kRunMs = 16000;
            static constexpr int32 kDebuffHoldMs = 20000;       ///< the debuff's duration put on it, past the first tick at 15 s (its own is 12 s)
            static constexpr uint32 kEndMs = 500;
            static constexpr uint32 kEnd = 2;
            static constexpr size_t kSteps = 3;
        };
    }

    void RegisterWarlockShadowEmbraceScenarios(Runner& r)
    {
        r.Register(new WarlockShadowEmbrace());
        r.Register(new WarlockBaneOfDoomEmbrace());
    }
}
