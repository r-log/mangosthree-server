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
 * @file ScenariosWarriorAngerManagement.cpp
 * @brief The scenario of the rage Anger Management gives in combat (1806).
 */

namespace Harness
{
    using namespace WarriorScenarios;

    namespace
    {
        /// The fingerprints of what the scenario stages, as prints.py writes them from the client data: Anger Management
        /// (12296), Disarm (676), the Battle stance (2457), Defensive State (5301, whose 5302 is absent), Victorious
        /// State (32215) and Victorious (32216), Power Word: Shield (17) and Divine Shield (642).
        std::vector<SpellPrint> const& AngerManagementPrints()
        {
            static std::vector<SpellPrint> const prints = WarriorPrints(
            {
            // 12296: 49 fields, fnv 619c298e
            { 12296, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 85 }, { "eff0.EffectBasePoints", 17 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 213 }, { "eff1.EffectBasePoints", 25 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
            // 676: 72 fields, fnv 73594f3d
            { 676, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 67 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 87 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 127 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 278 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
            // 17: 26 fields, fnv bff13de9
            { 17, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 69 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            // 642: 72 fields, fnv 4b59fac0
            { 642, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", -50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 39 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 127 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 39 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 126 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
            });
            return prints;
        }

        /**
         * S1806 `warrior-anger-management`: a level 85 human warrior and a Camel three yards ahead of him. The Camel is made
         * his attacker by call (it attacks him and holds threat on him, as a creature fighting him does) and every swing it
         * makes at him is forced to miss, so he takes no damage and gains no rage from it; his own attack is stopped and he
         * swings nothing. Attack alone puts neither unit in combat, so at every step both are put in combat with each
         * other by call (SetInCombatWith each way, the Camel's threat on him). In that combat his rage is set to 0 and read
         * every 2 s, ten reads, first without Anger Management and then with it (12296, put on him by call at the
         * eleventh read, him the caster; effect 0 is aura 85 with misc 1 (rage) and base points 17: 17 tenths of a point, 1.7
         * rage, over each 5 s). Each read also notes whether he is in combat.
         *
         * `regen`: `<his rage gained over the nine intervals of the first ten reads>/<the same of the second ten>`. OK at
         * `0/61` or `0/62` on this tree: no gain without Anger Management; with it the aura's own periodic pays every 2 s,
         * the first tick 2 s after the aura lands (HandleModPowerRegen sets the period, Aura::PeriodicTick pays
         * Combat::AngerManagementTick: floor(6.8 n) - floor(6.8 (n - 1)) tenths for its tick n, 6, 7, 7, 7, 7), so the nine
         * intervals of 2 s each hold one tick of 6 or 7 tenths, 61 or 62 in all (the retail 4.3.4 sniff, build 15595: in-combat
         * steps of +6.83 every 2 s). The judge needs each of the nine intervals to be 6 or 7 and the sum 61 or 62: a second
         * source of rage paying beside the periodic would break the steps or the sum, BUG. The master paid 10 tenths every 3 s
         * (`0/50`, steps of 0 or 10), BUG.
         *
         * LEDGER_CLASS_W1 R13 was wrong: the path exists. Rage does not regenerate in combat except through this aura, and
         * aura 85 is read by the periodic, which pays rage the same in combat and out of it.
         */
        class WarriorAngerManagement : public WarriorProofScenario
        {
        public:
            WarriorAngerManagement() : WarriorProofScenario("warrior-anger-management", 1806, "angerregen") {}

        protected:
            bool TakesDamage() const override { return true; }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps;
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    steps.push_back(Wait(kStepMs));
                }
                return steps;
            }

            std::vector<SpellPrint> Prints() const override { return AngerManagementPrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (atRead || !p || !camel || k >= kReads * 2)
                {
                    return;
                }
                if (k == 0)
                {
                    // the Camel his attacker, its swings forced to miss; his own attack stopped
                    camel->Combat().AddThreat(p, 100.0f);
                    m_victim = camel->Combat().Attack(p, false) && camel->getVictim() == p;
                    for (uint32 i = 0; i < kArmedMisses; ++i)
                    {
                        Force(*camel, Combat::ForcedRoll::WhiteSwing, Combat::ForcedOutcome::Miss);
                    }
                    p->Combat().AttackStop();
                    SetRage(*p, 0);
                }
                else if (k == kReads)
                {
                    PutAura(p, kAngerManagement, p);
                    SetRage(*p, 0);
                }
                // Attack(p, false) sets the Camel's victim and neither unit enters combat: out of combat his rage decays and
                // takes back the aura's tick. Both are put in combat at every step, the Camel with its threat on him.
                p->Combat().SetInCombatWith(camel);
                camel->Combat().SetInCombatWith(p);
                camel->Combat().AddThreat(p, 100.0f);
                m_rage[k] = p->GetPower(POWER_RAGE);
                m_combat[k] = p->IsInCombat() ? 1 : 0;
                m_held[k] = p->Auras().HasAura(kAngerManagement) ? 1 : 0;
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(uint32(kSteps)) + ")";
                }
                int64 const without = int64(m_rage[kReads - 1]) - int64(m_rage[0]);
                int64 const with = int64(m_rage[2 * kReads - 1]) - int64(m_rage[kReads]);
                bool inCombat = m_victim;
                bool heldRight = true;
                bool steady = m_rage[kReads - 1] >= m_rage[0] && m_rage[2 * kReads - 1] >= m_rage[kReads];
                std::string gains;
                for (uint32 k = 0; k < 2 * kReads; ++k)
                {
                    inCombat = inCombat && m_combat[k] == 1;
                    heldRight = heldRight && m_held[k] == (k < kReads ? 0u : 1u);
                    if (k > kReads)
                    {
                        uint32 const step = m_rage[k] >= m_rage[k - 1] ? m_rage[k] - m_rage[k - 1] : 1000;
                        gains += (gains.empty() ? "" : "/") + std::to_string(step);
                        steady = steady && (step == 6 || step == 7);
                    }
                }
                std::string const value = "regen=" + std::to_string(without) + "/" + std::to_string(with);
                bool const ok = inCombat && heldRight && steady && without == 0 && with >= 61 && with <= 62;
                std::string const detail =
                    "in combat with the Camel at every read: " + std::string(inCombat ? "yes" : "no") + "; Anger Management held at the "
                    "second ten reads only: " + (heldRight ? "yes" : "no") + "; the gains of the nine intervals with it (tenths of a "
                    "point, each 6 or 7): " + gains;
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kAngerManagement = 12296;
            static constexpr uint32 kStepMs = 2000;
            static constexpr uint32 kReads = 10;
            static constexpr uint32 kSteps = 2 * kReads + 1;
            static constexpr uint32 kArmedMisses = 80;

            bool m_victim = false;
            uint32 m_rage[2 * kReads] = {};
            uint32 m_combat[2 * kReads] = {};
            uint32 m_held[2 * kReads] = {};
        };
    }

    void RegisterWarriorAngerManagementScenarios(Runner& r)
    {
        r.Register(new WarriorAngerManagement());
    }
}
