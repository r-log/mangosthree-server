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
#include "spells/SpellCooldownMgr.h"

#include <algorithm>
#include <cstdlib>
#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosPaladinSacredShield.cpp
 * @brief The scenario of Sacred Shield (2089): the absorb comes only when a hit leaves the paladin below 30 percent
 * of his maximum health, and at most once a minute.
 */

namespace Harness
{
    using namespace PaladinScenarios;

    namespace
    {
        /// The fingerprints of what scenario 2089 puts on him beyond the base prints (the seals, the auras and what
        /// they trigger): Sacred Shield (85285) and the absorb it casts (96263), as prints.py writes them from the
        /// client data.
        std::vector<SpellPrint> const& SacredShieldPrints()
        {
            static std::vector<SpellPrint> const prints = PaladinPrints(
            {
// 85285: 26 fields, fnv a9df2846
{ 85285, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.EffectTriggerSpell", 96263 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 96263: 49 fields, fnv d2a18765
{ 96263, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 69 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 118 }, { "eff1.EffectBasePoints", 20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
            });
            return prints;
        }

        /**
         * S2089 `paladin-sacred-shield`: a level 85 human paladin with no talents and no gear, Sacred Shield (85285,
         * a tier 3 talent: its holder put on him by call, with him as its caster, and not taught) and the Camel three
         * yards ahead, whose white swing at him is pinned to 2000 damage (his armor off, the outcome forced to a plain
         * hit). Four steps, each acting at its start with his maximum health set to 100000, his health set as named,
         * the absorb's holder (96263) taken off him and the Camel's swing made once; the absorb is read at the step's
         * read. The time to the next step is named in brackets:
         *  - 0 (3 s): his health at 50000: the hit leaves 48000, 48 percent: no absorb;
         *  - 1 (10 s): his health at 26000: the hit leaves 24000, 24 percent: the absorb;
         *  - 2 (61 s): his health at 21000, 10 s after the absorb: the hit leaves 19000, 19 percent, below the line,
         *    but the proc cooldown holds: no absorb;
         *  - 3 (3 s): his health at 21000, 61 s after step 2, the proc cooldown and the stored cooldown of 96263
         *    cleared by call (the 60 s of the world database's row run on a clock the stepped harness does not run
         *    out): the hit leaves 19000: the absorb again.
         * The absorb is 1 and 2.8 of his attack power (the 4.3.4 text of 85285: "absorbs ${(($96263m1+$96263M1)/2)+
         * ($AP*2.8)}", the share a spell_bonus_data row of 96263 holds), the larger of his melee and ranged attack
         * power read at the act, cut to an integer as the engine cuts it: judged within 5 percent and 5 points of
         * 1 + the cut share.
         *
         * `sacredShield`: `shield=<0 or 1 at each step>,amount=<yes or no>` (one line), a 1 for a holder of 96263
         * on him at the step's read and `amount` whether every holder's first effect is within the band above. OK at
         * `shield=0/1/0/1,amount=yes`: only a hit that leaves him below 30 percent gives the absorb, and not twice
         * within the minute. At the W3 master (world 22.16.048: the row's 60 s proc cooldown is there, the health
         * test is not) the first hit, at 48 percent, already gives it and its cooldown holds the second hit back:
         * `shield=1/0/0/1,amount=yes` (BUG). INVALID when the talent's holder is not on him at a step, or a swing took
         * no health.
         */
        class PaladinSacredShield : public PaladinProofScenario
        {
        public:
            PaladinSacredShield() : PaladinProofScenario("paladin-sacred-shield", 2089, "sacredShield") {}

        protected:
            /// The Camel's swing takes health off him.
            bool TakesDamage() const override { return true; }

            void AfterStage(Player& p) override
            {
                PutAura(&p, kSacredShieldTalent, &p);
                m_rec.Note(std::string("Sacred Shield on him by call: ") +
                           (p.Auras().HasAura(kSacredShieldTalent) ? "held" : "NOT held"));
            }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps;
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    steps.push_back(Wait(kStepMs[k]));
                }
                return steps;
            }

            std::vector<SpellPrint> Prints() const override { return SacredShieldPrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (!p)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (atRead)
                {
                    reads["shield"] = Holds(p, kAbsorb);
                    reads["amount"] = int64(FirstAmount(*p, kAbsorb));
                    return;
                }
                if (!camel)
                {
                    return;
                }
                reads["talent"] = Holds(p, kSacredShieldTalent);
                p->Auras().RemoveAurasDueToSpell(kAbsorb);
                if (k == kClearedStep)
                {
                    // the proc cooldown (a minute, the world row's) and the stored cooldown of the absorb run on clocks
                    // the stepped harness does not advance: taken off by call, as 61 s would
                    p->Casting().GetSpellCooldownMgr().RemoveProcCooldown(kAbsorb);
                    p->Casting().RemoveSpellCooldown(kAbsorb, true);
                }
                StageMaxHealth(*p, kMaxHealth);
                p->SetHealth(kHealthBefore[k]);
                NoArmor(*p);
                CamelDamage(*camel, kSwingDamage);
                HoldInCombat(*p, *camel);
                DropForced();
                Force(*camel, Combat::ForcedRoll::WhiteSwing, Combat::ForcedOutcome::Hit);
                reads["ap"] = int64(std::max(p->GetTotalAttackPowerValue(BASE_ATTACK),
                                             p->GetTotalAttackPowerValue(RANGED_ATTACK)));
                uint32 const before = p->GetHealth();
                camel->Combat().AttackerStateUpdate(p);
                reads["before"] = int64(before);
                reads["took"] = int64(before) - int64(p->GetHealth());
                DropForced();
                m_rec.Note("step " + U(k + 1) + ": his health " + U(before) + " of " + U(p->GetMaxHealth()) +
                           " before the Camel's swing, " + std::to_string(reads["took"]) + " taken");
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " +
                           U(uint32(kSteps)) + ")";
                }
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    if (Kept(st, k, "talent") != 1)
                    {
                        return "INVALID(the talent's holder was not on him at step " + U(k + 1) + ")";
                    }
                    if (Kept(st, k, "took") <= 0)
                    {
                        return "INVALID(the Camel's swing of step " + U(k + 1) + " took no health off him)";
                    }
                }
                std::string shield;
                bool fits = true;
                std::string detail;
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    bool const held = Kept(st, k, "shield") == 1;
                    shield += (k ? "/" : "") + std::string(held ? "1" : "0");
                    if (held)
                    {
                        int64 const share = int64(2.8f * float(Kept(st, k, "ap")));
                        int64 const want = 1 + share;
                        int64 const amount = Kept(st, k, "amount");
                        bool const inBand = std::llabs(amount - want) <= want / 20 + 5 && share > 0;
                        fits = fits && inBand;
                        detail += "step " + U(k + 1) + ": the absorb " + std::to_string(amount) + " (" +
                                  std::to_string(want) + " wanted, 1 + 2.8 of his attack power " +
                                  std::to_string(Kept(st, k, "ap")) + "); ";
                    }
                }
                bool const any = shield.find('1') != std::string::npos;
                std::string const value = "shield=" + shield + ",amount=" + Word(any && fits);
                bool const ok = value == kWanted;
                std::string const detail2 =
                    "Sacred Shield gives its absorb only when a hit leaves him below 30 percent of his maximum health "
                    "(the hits left him at 48, 24, 19 and 19 percent), at most once a minute (the third hit, 10 s "
                    "after the second, none; the fourth, with the cooldown cleared, again); " + detail;
                return value + (ok ? "(OK: " : "(BUG: ") + detail2 + ")";
            }

        private:
            static constexpr uint32 kSacredShieldTalent = 85285;
            static constexpr uint32 kAbsorb = 96263;
            static constexpr size_t kSteps = 4;
            /// The time from each step to the next: 3 s after the first hit, 10 s from the second to the third, 61 s
            /// from the third to the fourth, a last wait.
            static constexpr uint32 kStepMs[kSteps] = { 3000, 10000, 61000, 3000 };
            /// The step whose act takes the proc cooldown off him.
            static constexpr uint32 kClearedStep = 3;
            static constexpr uint32 kMaxHealth = 100000;
            static constexpr uint32 kHealthBefore[kSteps] = { 50000, 26000, 21000, 21000 };
            static constexpr uint32 kSwingDamage = 2000;

            /// The value the line reads at the head.
            static constexpr char const* kWanted = "shield=0/1/0/1,amount=yes";
        };
    }

    void RegisterPaladinSacredShieldScenarios(Runner& r)
    {
        r.Register(new PaladinSacredShield());
    }
}
