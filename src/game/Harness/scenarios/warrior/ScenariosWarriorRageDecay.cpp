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

#include <string>
#include <vector>

/**
 * @file ScenariosWarriorRageDecay.cpp
 * @brief The scenario of a warrior's rage out of combat (1983): the decay and Anger Management's tick.
 */

namespace Harness
{
    using namespace WarriorScenarios;

    namespace
    {
        /// The fingerprints of Anger Management (12296), Battle Shout (6673) and the rage it gives (92049), as prints.py
        /// writes them from the client data; the base prints come from WarriorPrints.
        std::vector<SpellPrint> const& RageDecayPrints()
        {
            static std::vector<SpellPrint> const prints = WarriorPrints(
            {
// 12296: 49 fields, fnv 619c298e
{ 12296, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 85 }, { "eff0.EffectBasePoints", 17 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 213 }, { "eff1.EffectBasePoints", 25 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 6673: 72 fields, fnv 70500e8d
{ 6673, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 29 }, { "eff0.EffectBasePoints", 15 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 10 }, { "eff0.ImplicitTarget_0", 56 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 29 }, { "eff1.EffectBasePoints", 15 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 1 }, { "eff1.EffectRadiusIndex_0", 10 }, { "eff1.ImplicitTarget_0", 56 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 64 }, { "eff2.EffectBasePoints", 100 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectTriggerSpell", 92049 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 92049: 49 fields, fnv 8989968c
{ 92049, { { "eff0.present", 1 }, { "eff0.Effect", 30 }, { "eff0.EffectBasePoints", 200 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 94 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
            });
            return prints;
        }

        /**
         * S1983 `warrior-rage-decay`: a level 85 human warrior with no talents and a Camel three yards ahead, out of combat
         * (both units' combat taken off by call at each phase's first act), his rage read at the start of every step, 2 s
         * apart, in three phases:
         *  - `fury`: no Anger Management; rage 50 (500 tenths) set in the first act, six reads, five steps;
         *  - `arms`: Anger Management (12296, put on him by call, he its caster), rage set to 50 again, six reads, five steps;
         *  - `shout`: Battle Shout (6673, cast by call at himself, out of combat) with Anger Management held, rage set to 50
         *    before it; the read after the cast, then four reads, four steps. The shout gives 20 rage and, for 6 s, stops
         *    the decay (aura 94 of Shout Rage Bonus 92049), so Anger Management's tick shows alone.
         *
         * A warrior's rage falls 2.5 a tick of 2 s out of combat (1.25 a second; the retail 4.3.4 sniff, build 15595: 243
         * steps with Anger Management running, mean -18.27 over 2008.7 ms), and Anger Management pays its rage every 2 s as
         * 6 or 7 tenths (6.8; in combat the sniff reads +6.83 a step). The steps are judged as a set: a decay tick and an
         * Anger Management tick fall once each in every 2 s window, and a read landing on either side of a tick moves one
         * tick between two windows.
         *
         * `decay`: `fury=<the five steps>,arms=<the five steps>,shout=<the four steps>`, tenths. OK at `fury=-25` five times,
         * `arms` each -18 or -19 (the judge allows -25 to -11 a step) and -91 over the five (five Anger Management ticks pay
         * 34 exactly), and `shout` the first two steps +6 or +7 and the last -18 or -19. The master (BUG): `fury=-20` five
         * times, `arms=-20/-20/-10/-10/-20` (-80; Anger Management's first tick 5 s after it lands, then +10 every 3 s) and
         * `shout=0/0/+10/-10`.
         */
        class WarriorRageDecay : public WarriorProofScenario
        {
        public:
            WarriorRageDecay() : WarriorProofScenario("warrior-rage-decay", 1983, "rageDecay") {}

        protected:
            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps;
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    steps.push_back(Wait(kStepMs));
                }
                return steps;
            }

            std::vector<SpellPrint> Prints() const override { return RageDecayPrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (atRead || !p || !camel)
                {
                    return;
                }
                if (k == 0 || k == kArmsFirst || k == kShoutFirst)
                {
                    if (k == kArmsFirst || k == kShoutFirst)
                    {
                        p->Auras().RemoveAurasDueToSpell(kAngerManagement);
                        PutAura(p, kAngerManagement, p);
                    }
                    // out of combat: neither unit in combat with the other
                    p->Combat().CombatStop();
                    camel->Combat().CombatStop();
                    SetRage(*p, kRageStart);
                    if (k == kShoutFirst)
                    {
                        p->CastSpell(p, kBattleShout, true);
                    }
                }
                m_rage[k] = p->GetPower(POWER_RAGE);
                m_combat[k] = p->IsInCombat() ? 1 : 0;
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(uint32(kSteps)) + ")";
                }
                bool outOfCombat = true;
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    outOfCombat = outOfCombat && m_combat[k] == 0;
                }
                std::string fury, arms, shout;
                int64 furySum = 0, armsSum = 0;
                bool furyOk = true, armsOk = true;
                for (uint32 i = 1; i < 6; ++i)
                {
                    int64 const f = Diff(i);
                    int64 const a = Diff(kArmsFirst + i);
                    furySum += f;
                    armsSum += a;
                    furyOk = furyOk && f == -25;
                    armsOk = armsOk && a >= -25 && a <= -11;
                    fury += (fury.empty() ? "" : "/") + std::to_string(f);
                    arms += (arms.empty() ? "" : "/") + std::to_string(a);
                }
                int64 s[4] = { 0, 0, 0, 0 };
                for (uint32 i = 1; i <= 4; ++i)
                {
                    s[i - 1] = Diff(kShoutFirst + i);
                    shout += (shout.empty() ? "" : "/") + std::to_string(s[i - 1]);
                }
                bool const shoutOk = s[0] >= 6 && s[0] <= 7 && s[1] >= 6 && s[1] <= 7 && s[3] >= -19 && s[3] <= -18;
                std::string const value = "fury=" + fury + ",arms=" + arms + ",shout=" + shout;
                bool const ok = outOfCombat && furyOk && furySum == -125 && armsOk && armsSum == -91 && shoutOk;
                std::string const detail =
                    "out of combat at every read: " + std::string(outOfCombat ? "yes" : "no") + "; the decay is 2.5 rage a tick of 2 s "
                    "(-25 tenths) and Anger Management pays 6 or 7 tenths every 2 s, -91 over five steps with it; the shout's 6 s "
                    "show its ticks alone, as the retail 4.3.4 sniff reads them";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// His rage at read `k` less his rage at read `k - 1`, tenths.
            int64 Diff(uint32 k) const { return int64(m_rage[k]) - int64(m_rage[k - 1]); }

            static constexpr uint32 kAngerManagement = 12296;
            static constexpr uint32 kBattleShout = 6673;
            static constexpr uint32 kRageStart = 500;
            static constexpr uint32 kStepMs = 2000;
            static constexpr uint32 kArmsFirst = 6;
            static constexpr uint32 kShoutFirst = 12;
            static constexpr size_t kSteps = 17;

            uint32 m_rage[kSteps] = {};
            uint32 m_combat[kSteps] = {};
        };
    }

    void RegisterWarriorRageDecayScenarios(Runner& r)
    {
        r.Register(new WarriorRageDecay());
    }
}
