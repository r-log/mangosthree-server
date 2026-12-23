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

#include "Harness/scenarios/warrior/WarriorScenarioHelpers.h"

#include <map>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosWarriorBloodCraze.cpp
 * @brief The scenario of Blood Craze: the heal its buff makes over five ticks, with and without Field Dressing (1903).
 */

namespace Harness
{
    using namespace WarriorScenarios;

    namespace
    {
        /// The fingerprints of 1903: Mortal Strike (12294), Anger Management (12296), Two-Handed Weapon Specialization
        /// (12712), Strikes of Opportunity (76838) and War Academy rank 3 (84572) the Arms staging puts on him, Blood
        /// Craze rank 3 (16492) and its buff (16491), and Field Dressing rank 2 (84580), as prints.py writes them from
        /// the client data; the base prints (the stances, Defensive State, Victorious State and
        /// Victorious) come from WarriorPrints.
        std::vector<SpellPrint> const& BloodCrazePrints()
        {
            static std::vector<SpellPrint> const prints = WarriorPrints(
            {
// 12294: 72 fields, fnv eec36ce5
{ 12294, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 118 }, { "eff0.EffectBasePoints", -25 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 121 }, { "eff1.EffectBasePoints", 94 }, { "eff1.EffectBonusCoefficient", 1065353216 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 31 }, { "eff2.EffectBasePoints", 80 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectRealPointsPerLevel", 1065353216 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 12296: 49 fields, fnv 619c298e
{ 12296, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 85 }, { "eff0.EffectBasePoints", 17 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 213 }, { "eff1.EffectBasePoints", 25 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 12712: 26 fields, fnv c15687bd
{ 12712, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", 12 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 76838: 49 fields, fnv d9a90c41
{ 76838, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBonusCoefficient", 1074580685 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 68988035072 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 220 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 84572: 26 fields, fnv a0631a91
{ 84572, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 15 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 35459285647360 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 16492: 26 fields, fnv 2ee88f10
{ 16492, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 16491 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 16491: 26 fields, fnv d9ba2c6c
{ 16491, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 20 }, { "eff0.EffectAuraPeriod", 1000 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 84580: 72 fields, fnv 7ce72c5f
{ 84580, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 118 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectBasePoints", 20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 576460752303423488 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 108 }, { "eff2.EffectBasePoints", 20 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 22 }, { "eff2.EffectSpellClassMask.Flags", 576460752303423488 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
            });
            return prints;
        }

        /**
         * S1903 `warrior-blood-craze`: a level 85 human warrior in Battle Stance with maximum health 150000
         * (StageMaxHealth), staged as an Arms warrior (War Academy rank 3 names the tree) with Blood Craze rank 3
         * (16492, a Fury rank taught by its spell: the passive only, with 10 percent to proc), rage 0, his health at
         * half and a Camel three yards ahead. Each of the two steps is one blow:
         *  0. the Camel's white swing at him, a forced plain hit (a plain hit forced for it,
         *     UnitCombat::AttackerStateUpdate), with Blood Craze's roll answered through the proc seam (ForceProc):
         *     16491 on him for its 5000 ms, and the five ticks of its heal in the six seconds that follow. The blow is
         *     a plain hit on purpose: it needs world content 22.16.040 (DB-WR3 deletes the proc row (16487, 127, ...,
         *     procEx 2) the 3.3.5 data left, which lets Blood Craze proc from critical hits taken alone; the 4.3.4 text
         *     says "after taking any damage"). On world 039 neither tree reads the buff, and a critical blow would hide
         *     the missing fix;
         *  1. Field Dressing rank 2 (84580) put on him by call, he its caster (a talent put on by call: rule 22 of the
         *     Warlock round), then the same blow: the same five ticks with the caster's +20% and the 6% healing
         *     received. The buff is taken off him between the blows and his health put back to half, so that every tick
         *     sends its log (a tick at the maximum sends none).
         *
         * Blood Craze's text: "regenerate ${$16491m1/2}% of your total Health over $16491d": the buff's first effect
         * holds 6 (aura 20, OBS_MOD_HEALTH, every 1000 ms over 5000 ms), half of it is 3% over five ticks, 0.6% of his
         * maximum health a tick, 900 at 150000. Field Dressing (84580: effect 1 and effect 2 each +20% on the mask word
         * 0x8000000 the buff carries, the first on the damage operation and the second on the DoT operation) reaches a
         * periodic heal through the DoT operation alone (UnitCombat::SpellHealingBonusDone), but the buff's damage
         * class is none (its SpellCategories row 2463 is missing) and that function returns before the step, so the
         * hook applies the operation once; with the +6% healing received (effect 0) at the tick the tick is 900 x 1.2 x
         * 1.06 = 1144, the engine's rounding one point either side. The retail 4.3.4 sniff (build 15595, 2012-05-28)
         * shows 361 ticks of 16491, the median 0.765% of the maximum health = 0.6% x 1.2 x 1.06.
         *
         * `bloodCraze`: `held=<buff>/<its duration in ms>,ticks=<ticks of the first blow>x<ticks of the second>,
         * heal=<a tick>,fd=<a tick with Field Dressing>`. OK at `held=16491/5000,ticks=5x5,heal=900,fd=1144` (the Field
         * Dressing tick 1143 to 1145) on the head, world 22.16.040; the master's buff heals the whole 6% a tick
         * (heal=9000, and fd=9539, the engine's rounding of 9000 x 1.06, with the healing received: BUG). Every tick of
         * each blow is judged.
         */
        class WarriorBloodCraze : public WarriorProofScenario
        {
        public:
            WarriorBloodCraze() : WarriorProofScenario("warrior-blood-craze", 1903, "bloodCraze") {}

        protected:
            bool TakesDamage() const override { return true; }
            bool Heals() const override { return true; }

            std::vector<std::pair<uint32, uint32> > Talents() const override { return ArmsTalents({ kWarAcademyRank3 }); }

            std::vector<uint32> KitSpells() const override { return { kBloodCrazeRank3 }; }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps;
                steps.push_back(Wait(kBuffWindowMs));       // k0: the blow at its act; the five ticks follow
                steps.push_back(Wait(kBuffWindowMs));       // k1: Field Dressing, then the blow at its act
                return steps;
            }

            std::vector<SpellPrint> Prints() const override { return BloodCrazePrints(); }

            void AfterStage(Player& p) override
            {
                EnterStance(p, kBattleStance);
                SetRage(p, 0);
                m_maxHealth = StageMaxHealth(p, kHealth);
                m_rec.Note("his maximum health " + U(m_maxHealth));
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps || !p || !camel)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (atRead)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                p->Auras().RemoveAurasDueToSpell(kBuff);
                p->SetHealth(p->GetMaxHealth() / 2);
                if (k == 1)
                {
                    PutAura(p, kFieldDressingRank2, p);
                    reads["fieldDressing"] = Holds(p, kFieldDressingRank2);
                    m_rec.Note("Field Dressing rank 2 put on him by call, he its caster: " + HolderOf(p, kFieldDressingRank2));
                }
                reads["maxHealth"] = int64(p->GetMaxHealth());      // what the hook reads when it makes the tick
                DropForced();
                DropForcedProcs();
                ForceProc(*p, kBloodCrazeRank3, true);
                Force(*camel, Combat::ForcedRoll::WhiteSwing, Combat::ForcedOutcome::Hit);
                camel->Combat().AttackerStateUpdate(p);
                p->Combat().AttackStop();
                DropForced();
                DropForcedProcs();
                reads["held"] = Holds(p, kBuff);
                reads["left"] = HolderDuration(p, kBuff);
                m_rec.Note("after the Camel's blow: " + HolderOf(p, kBuff) + ", his health " + U(p->GetHealth()) + "/" + U(p->GetMaxHealth()));
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(uint32(kSteps)) + ")";
                }
                std::vector<PeriodicTickRead> const first = PeriodicTicksOf(0, kBuff);
                std::vector<PeriodicTickRead> const withFieldDressing = PeriodicTicksOf(1, kBuff);
                int64 const heal = first.empty() ? -1 : first[0].amount;
                int64 const fd = withFieldDressing.empty() ? -1 : withFieldDressing[0].amount;
                bool const held = Kept(st, 0, "held") == 1;
                int64 const left = Kept(st, 0, "left");
                // the tick the text and the data give at the maximum health the hook read: the effect's 6 halved (the
                // text's $16491m1/2) over the five ticks of 5000 ms every 1000 ms, as a percent of it
                int64 const wantHeal = Kept(st, 0, "maxHealth") * kPoints / kHalving / kTicks / 100;
                int64 const wantFd = int64(double(Kept(st, 1, "maxHealth") * kPoints / kHalving / kTicks / 100 * 12 / 10) * 1.06);
                bool crit = false;
                bool everyHeal = !first.empty();
                bool everyFd = !withFieldDressing.empty();
                for (PeriodicTickRead const& tick : first)
                {
                    crit = crit || tick.crit;
                    everyHeal = everyHeal && tick.amount == wantHeal;
                }
                for (PeriodicTickRead const& tick : withFieldDressing)
                {
                    crit = crit || tick.crit;
                    everyFd = everyFd && tick.amount >= wantFd - 1 && tick.amount <= wantFd + 1;
                }
                std::string const value = std::string("held=") + (held ? U(kBuff) : "0") + "/" + std::to_string(left) + ",ticks=" +
                                          U(uint32(first.size())) + "x" + U(uint32(withFieldDressing.size())) + ",heal=" +
                                          std::to_string(heal) + ",fd=" + std::to_string(fd);
                bool const ok = held && left == 5000 && first.size() == kTicks && withFieldDressing.size() == kTicks && !crit &&
                                everyHeal && Kept(st, 1, "fieldDressing") == 1 && Kept(st, 1, "held") == 1 && everyFd;
                std::string const detail =
                    "Blood Craze's buff (16491) heals half of its first effect's 6 as a percent of his maximum health over its five "
                    "ticks, 0.6% a tick, never a critical; with Field Dressing the tick is 1.2 x 1.06 of that, each taken once; the "
                    "master's buff heals the whole 6% a tick";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// Blood Craze's heal: aura 20 bp 6, every 1000 ms, 5000 ms
            static constexpr uint32 kBuff = 16491;
            /// Blood Craze (Fury), rank 3: the proc of 16491
            static constexpr uint32 kBloodCrazeRank3 = 16492;
            /// War Academy (10134), rank 3: names the Arms tree
            static constexpr uint32 kWarAcademyRank3 = 84572;
            /// Field Dressing (11163), rank 2: put on by call
            static constexpr uint32 kFieldDressingRank2 = 84580;
            static constexpr int64 kPoints = 6;                         ///< 16491's first effect
            static constexpr int64 kHalving = 2;                        ///< the text's $16491m1/2
            static constexpr size_t kTicks = 5;                         ///< 5000 ms over 1000 ms
            static constexpr uint32 kHealth = 150000;
            static constexpr uint32 kBuffWindowMs = 6000;               ///< the buff's 5000 ms and a margin
            static constexpr size_t kSteps = 2;

            uint32 m_maxHealth = 0;
        };
    }

    void RegisterWarriorBloodCrazeScenarios(Runner& r)
    {
        r.Register(new WarriorBloodCraze());
    }
}
