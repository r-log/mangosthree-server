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
 * @file ScenariosDeathKnightBoneShield.cpp
 * @brief Bone Shield's charges (2316).
 */

namespace Harness
{
    namespace
    {
        /// The spells the scenario below stages (Spell.dbc).
        constexpr uint32 kBoneShield = 49222;
        constexpr uint32 kShield = 17;                  ///< Power Word: Shield
        constexpr uint32 kFlashHeal = 2061;

        // --- 2316 --------------------------------------------------------------------------------------------------

        /**
         * S2316 `deathknight-bone-shield-charges`: Bone Shield (six charges) on him, the charges left read in the act
         * of each step, 2.5 s apart: `three` after three landed swings of the Camel in one act, `later` after one more,
         * `avoided` after a dodged one, `absorbed` after one that a Power Word: Shield takes whole, `heal` after a
         * friend's Flash Heal.
         *
         * OK at `three=5,later=4,avoided=4,absorbed=4,heal=4`: a charge only for a hit that left damage, one in 2 s.
         * At the base (BUG) `three=3,later=2,avoided=2,absorbed=1,heal=1`.
         */
        class DeathKnightBoneShieldCharges : public DeathKnightProofScenario
        {
        public:
            DeathKnightBoneShieldCharges()
                : DeathKnightProofScenario("deathknight-bone-shield-charges", 2316, "deathknightBoneShield") {}

        protected:
            bool TakesDamage() const override { return true; }
            bool Heals() const override { return true; }            // the friend's

            std::vector<Step> Steps() const override
            {
                return std::vector<Step>(kSteps, Wait(kEveryMs));
            }

            std::vector<SpellPrint> Prints() const override
            {
                return DeathKnightPrints({
// 49222: 72 fields, fnv 305ca235
{ 49222, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 87 }, { "eff0.EffectBasePoints", -20 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 79 }, { "eff1.EffectBasePoints", 2 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 127 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 31 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 17: 26 fields, fnv bff13de9
{ 17, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 69 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 6788: 26 fields, fnv 1bb0030d
{ 6788, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 77 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 19 }, { "eff0.ImplicitTarget_0", 25 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 2061: 26 fields, fnv b42e3764
{ 2061, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectAmplitude", 1065353216 }, { "eff0.EffectBasePoints", 15 }, { "eff0.EffectBonusCoefficient", 1060739482 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 3 }, { "eff0.EffectRealPointsPerLevel", 1072902963 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps || !Mark(st, k, atRead) || atRead || !p || !camel)
                {
                    return;
                }

                switch (k)
                {
                    case 0:
                        p->CastSpell(p, kBoneShield, true);
                        m_staged = Charges(*p) == 6;
                        for (uint32 n = 0; n < 3; ++n)
                        {
                            Swing(*camel, *p, Combat::ForcedOutcome::Hit, true);
                        }
                        break;
                    case 1:
                        Swing(*camel, *p, Combat::ForcedOutcome::Hit, true);
                        break;
                    case 2:
                        Swing(*camel, *p, Combat::ForcedOutcome::Dodge, false);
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
                        Swing(*camel, *p, Combat::ForcedOutcome::Hit, false);
                        p->Auras().RemoveAurasDueToSpell(kShield);
                        break;
                    default:
                    {
                        Player* friendly = FriendCaster(CLASS_PRIEST);
                        uint32 const hurt = p->GetMaxHealth() / 2;
                        p->SetHealth(hurt);
                        if (friendly)
                        {
                            friendly->CastSpell(p, kFlashHeal, true);
                        }
                        m_staged = m_staged && p->GetHealth() > hurt;
                        GroupBreak(*p);
                        break;
                    }
                }
                m_left[k] = Charges(*p);
                m_rec.Note("step " + U(k) + " leaves " + U(m_left[k]) + " charges");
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
                    return "INVALID(Bone Shield, a swing or the heal did not do what the step needs)";
                }
                std::string const value = "three=" + U(m_left[0]) + ",later=" + U(m_left[1]) +
                                          ",avoided=" + U(m_left[2]) + ",absorbed=" + U(m_left[3]) +
                                          ",heal=" + U(m_left[4]);
                bool const ok = value == "three=5,later=4,avoided=4,absorbed=4,heal=4";
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "a charge goes only for a hit that left damage, at most one in 2 s)";
            }

        private:
            static constexpr size_t kSteps = 5;
            static constexpr uint32 kEveryMs = 2500;
            static constexpr int32 kShieldTakes = 10000000;

            static uint32 Charges(Player& p)
            {
                SpellAuraHolder const* holder = p.Auras().GetSpellAuraHolder(kBoneShield);
                return holder ? holder->GetAuraCharges() : 0;
            }

            /// One swing of the Camel at him from full health; `hurts` whether it must take health.
            void Swing(Creature& camel, Player& p, Combat::ForcedOutcome forced, bool hurts)
            {
                p.SetHealth(p.GetMaxHealth());
                StagedWarriorScenario::CamelSwing const swing =
                    StagedWarriorScenario::CamelSwingsAt(camel, p, forced, m_rec);
                m_staged = m_staged && swing.answered && (swing.damage > 0) == hurts &&
                           (hurts || forced == Combat::ForcedOutcome::Dodge || swing.absorbed > 0);
            }

            uint32 m_left[kSteps] = {};
            bool m_staged = false;
        };
    }

    void RegisterDeathKnightBoneShieldScenarios(Runner& r)
    {
        r.Register(new DeathKnightBoneShieldCharges());
    }
}
