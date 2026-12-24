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

#include "Harness/scenarios/deathknight/DeathKnightScenarioHelpers.h"

#include <string>
#include <vector>

/**
 * @file ScenariosDeathKnightDeathEater.cpp
 * @brief The stacks of Death Eater 90507 from the damage four piece bonus of tier 11 (2235).
 */

namespace Harness
{
    namespace
    {
        /// The spells the scenario stages (Spell.dbc).
        constexpr uint32 kBloodTap = 45529;
        constexpr uint32 kKillingMachine = 51124;
        constexpr uint32 kBloodOfTheNorth = 54637;
        constexpr uint32 kSetBonus = 90459;
        constexpr uint32 kDeathEater = 90507;

        // --- 2235 --------------------------------------------------------------------------------------------------

        /**
         * S2235 `deathknight-death-eater`: the set bonus 90459 taught, all in one act, Death Eater taken off before
         * each part. Killing Machine's buff 51124 cast on him once (`km`) and again (`twice`), as its talent's proc
         * does; Blood Tap 45529 on ready runes (`tap`); Blood Tap with Blood of the North 54637 holding both blood runes
         * already (`north`). Each number is the stacks of Death Eater.
         */
        class DeathKnightDeathEater : public DeathKnightProofScenario
        {
        public:
            DeathKnightDeathEater() : DeathKnightProofScenario("deathknight-death-eater", 2235, "deathEater") {}

        protected:
            std::vector<uint32> KitSpells() const override { return { kBloodTap, kSetBonus }; }

            bool TakesDamage() const override { return true; }      // Blood Tap costs health

            std::vector<Step> Steps() const override { return { Wait(kEveryMs) }; }

            std::vector<SpellPrint> Prints() const override
            {
                return DeathKnightPrints({
// 45529: 49 fields, fnv 3db51b8f
{ 45529, { { "eff0.present", 1 }, { "eff0.Effect", 146 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 3 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 249 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_1", 3 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 51124: 26 fields, fnv a4ceba05
{ 51124, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 7 }, { "eff0.EffectSpellClassMask.Flags", 562967133290496 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 54637: 49 fields, fnv 6f476ebc
{ 54637, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 249 }, { "eff0.EffectBasePoints", 2 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_1", 3 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 249 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_1", 3 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 90459: 26 fields, fnv 951e172d
{ 90459, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 7 }, { "eff0.EffectSpellClassMask.Flags", 19327352832 }, { "eff0.EffectSpellClassMask.Flags2", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 90507: 26 fields, fnv 50a7d9a1
{ 90507, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 166 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                if (k >= kSteps || !Mark(st, k, atRead) || atRead || !p)
                {
                    return;
                }

                m_holds = p->Auras().HasAura(kSetBonus);
                Clear(*p);
                p->CastSpell(p, kKillingMachine, true);
                m_machine = Stacks(*p);
                p->CastSpell(p, kKillingMachine, true);
                m_twice = Stacks(*p);

                Clear(*p);
                m_tap = Tap(*p);

                Clear(*p);
                p->CastSpell(p, kBloodOfTheNorth, true);
                m_north = Tap(*p);
                m_turned = p->Auras().HasAura(kBloodOfTheNorth);
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the step did not run)";
                }
                if (!m_holds || !m_turned)
                {
                    return "INVALID(the set bonus or Blood of the North did not hold)";
                }
                std::string const value = "km=" + std::to_string(m_machine) + ",twice=" + std::to_string(m_twice) +
                                          ",tap=" + std::to_string(m_tap) + ",north=" + std::to_string(m_north);
                return value + (value == "km=1,twice=2,tap=1,north=0" ? "(OK: " : "(BUG: ") +
                       "a Killing Machine proc and a rune Blood Tap turns give a stack of Death Eater)";
            }

        private:
            static constexpr size_t kSteps = 1;
            static constexpr uint32 kEveryMs = 1500;

            /// Death Eater, Blood Tap and Killing Machine off him, his runes ready at their base types.
            static void Clear(Player& p)
            {
                p.Auras().RemoveAurasDueToSpell(kDeathEater);
                p.Auras().RemoveAurasDueToSpell(kBloodTap);
                p.Auras().RemoveAurasDueToSpell(kKillingMachine);
                ReadyRunes(p);
            }

            static uint32 Stacks(Player const& p)
            {
                SpellAuraHolder const* holder = p.Auras().GetSpellAuraHolder(kDeathEater);
                return holder ? holder->GetStackAmount() : 0;
            }

            /// One Blood Tap, and the stacks after it.
            static uint32 Tap(Player& p)
            {
                ReadyAgain(p, kBloodTap);
                p.CastSpell(&p, kBloodTap, false);
                return Stacks(p);
            }

            uint32 m_machine = 0;
            uint32 m_twice = 0;
            uint32 m_tap = 0;
            uint32 m_north = 0;
            bool m_holds = false;
            bool m_turned = false;
        };
    }

    void RegisterDeathKnightDeathEaterScenarios(Runner& r)
    {
        r.Register(new DeathKnightDeathEater());
    }
}
