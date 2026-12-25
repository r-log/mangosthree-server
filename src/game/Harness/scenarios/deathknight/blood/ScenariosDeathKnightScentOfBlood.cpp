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
 * @file ScenariosDeathKnightScentOfBlood.cpp
 * @brief Which hits give Scent of Blood, and how often (2317).
 */

namespace Harness
{
    namespace
    {
        /// The spells the scenario below stages (Spell.dbc).
        constexpr uint32 kScentOfBlood = 49509;         ///< rank 3
        constexpr uint32 kScentBuff = 50421;
        constexpr uint32 kShield = 17;                  ///< Power Word: Shield

        // --- 2317 --------------------------------------------------------------------------------------------------

        /**
         * S2317 `deathknight-scent-of-blood-gain`: rank 3 on him, its chance forced to land, the buff taken off before
         * each step, 1.5 s apart; the stacks of the buff after a swing of the Camel that is `dodge`d, `parry`d, lands
         * (`hit`), or is taken whole by a shield (`absorbed`), and after `twice`: two dodged swings in one act with the
         * buff taken off between them.
         *
         * OK at `dodge=3,parry=3,hit=3,absorbed=0,twice=0`: not from an absorbed hit, at most every half second. At the
         * base (BUG) all 3.
         */
        class DeathKnightScentOfBloodGain : public DeathKnightProofScenario
        {
        public:
            DeathKnightScentOfBloodGain()
                : DeathKnightProofScenario("deathknight-scent-of-blood-gain", 2317, "deathknightScentOfBlood") {}

        protected:
            bool TakesDamage() const override { return true; }

            std::vector<Step> Steps() const override
            {
                return std::vector<Step>(kSteps, Wait(kEveryMs));
            }

            std::vector<SpellPrint> Prints() const override
            {
                return DeathKnightPrints({
// 49509: 72 fields, fnv d86c4abe
{ 49509, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 50421 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 42 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectTriggerSpell", 50421 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 42 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectTriggerSpell", 50421 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 50421: 26 fields, fnv 053c95c4
{ 50421, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 1206 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 1206: not in Spell.dbc
{ 1206, { { "absent", 1 } } },
// 17: 26 fields, fnv bff13de9
{ 17, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 69 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 6788: 26 fields, fnv 1bb0030d
{ 6788, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 77 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 19 }, { "eff0.ImplicitTarget_0", 25 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps || !Mark(st, k, atRead) || atRead || !p || !camel)
                {
                    return;
                }

                if (k == 0)
                {
                    m_staged = GiveTwoHander(*p) != NULL;
                    PutAura(p, kScentOfBlood, p);
                    m_staged = m_staged && Holds(p, kScentOfBlood) == 1;
                }
                DropForcedProcs();
                ForceProcs(*p, kScentOfBlood, true);
                p->Auras().RemoveAurasDueToSpell(kScentBuff);

                switch (k)
                {
                    case 0:
                        Swing(*camel, *p, Combat::ForcedOutcome::Dodge);
                        break;
                    case 1:
                        Swing(*camel, *p, Combat::ForcedOutcome::Parry);
                        break;
                    case 2:
                        Swing(*camel, *p, Combat::ForcedOutcome::Hit);
                        break;
                    case 3:
                        PutAura(p, kShield, p);
                        if (SpellAuraHolder* holder = p->Auras().GetSpellAuraHolder(kShield))
                        {
                            if (Aura* aura = holder->GetAuraByEffectIndex(EFFECT_INDEX_0))
                            {
                                aura->GetModifier()->m_amount = kShieldTakes;
                            }
                        }
                        m_staged = m_staged && Swing(*camel, *p, Combat::ForcedOutcome::Hit).damage == 0;
                        p->Auras().RemoveAurasDueToSpell(kShield);
                        break;
                    default:
                        Swing(*camel, *p, Combat::ForcedOutcome::Dodge);
                        m_staged = m_staged && Stacks(*p) == 3;
                        p->Auras().RemoveAurasDueToSpell(kScentBuff);
                        Swing(*camel, *p, Combat::ForcedOutcome::Dodge);
                        break;
                }
                m_stacks[k] = Stacks(*p);
                m_rec.Note("step " + U(k) + " leaves " + U(m_stacks[k]) + " stacks");
                DropForcedProcs();
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(a step did not run)";
                }
                if (!m_staged)
                {
                    return "INVALID(the weapon, the talent or a swing did not do what the step needs)";
                }
                std::string const value = "dodge=" + U(m_stacks[0]) + ",parry=" + U(m_stacks[1]) +
                                          ",hit=" + U(m_stacks[2]) + ",absorbed=" + U(m_stacks[3]) +
                                          ",twice=" + U(m_stacks[4]);
                bool const ok = value == "dodge=3,parry=3,hit=3,absorbed=0,twice=0";
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "a dodge, a parry or a hit that hurts gives the three stacks, at most every half second)";
            }

        private:
            static constexpr size_t kSteps = 5;
            static constexpr uint32 kEveryMs = 1500;
            static constexpr int32 kShieldTakes = 10000000;

            static uint32 Stacks(Player& p)
            {
                SpellAuraHolder const* holder = p.Auras().GetSpellAuraHolder(kScentBuff);
                return holder ? holder->GetStackAmount() : 0;
            }

            /// One swing of the Camel at him from full health, its outcome forced.
            StagedWarriorScenario::CamelSwing Swing(Creature& camel, Player& p, Combat::ForcedOutcome forced)
            {
                p.SetHealth(p.GetMaxHealth());
                StagedWarriorScenario::CamelSwing const swing =
                    StagedWarriorScenario::CamelSwingsAt(camel, p, forced, m_rec);
                m_staged = m_staged && swing.answered;
                return swing;
            }

            uint32 m_stacks[kSteps] = {};
            bool m_staged = false;
        };
    }

    void RegisterDeathKnightScentOfBloodScenarios(Runner& r)
    {
        r.Register(new DeathKnightScentOfBloodGain());
    }
}
