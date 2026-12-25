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
 * @file ScenariosDeathKnightCrimsonScourge.cpp
 * @brief Which attacks give Crimson Scourge's free Blood Boil (2318).
 */

namespace Harness
{
    namespace
    {
        /// The spells the scenario below stages (Spell.dbc).
        constexpr uint32 kCrimsonScourge = 81136;       ///< rank 2
        constexpr uint32 kFreeBoil = 81141;
        constexpr uint32 kBloodBoil = 48721;
        constexpr uint32 kBloodPlague = 55078;
        constexpr uint32 kPlagueStrike = 45462;
        constexpr uint32 kDarkCommand = 56222;

        // --- 2318 --------------------------------------------------------------------------------------------------

        /**
         * S2318 `deathknight-crimson-scourge`: rank 2 on him with a two-hander, its chance forced to land, the free
         * Blood Boil (81141) taken off before each step; whether he holds it after: `none`, a landed white swing at the
         * Camel with no disease; `other`, with another death knight's Blood Plague on it; `own`, with his; `strike`, a
         * Plague Strike; `taunt`, Dark Command. Then `boil`: with 81141 and every rune spent, Blood Boil goes off (1),
         * whether 81141 is left, and his runic power from 0.
         *
         * OK at `none=no,other=no,own=yes,strike=yes,taunt=no,boil=1/no/0`. At the base (BUG)
         * `none=yes,other=yes,own=yes,strike=yes,taunt=no,boil=1/no/0`.
         */
        class DeathKnightCrimsonScourge : public DeathKnightProofScenario
        {
        public:
            DeathKnightCrimsonScourge()
                : DeathKnightProofScenario("deathknight-crimson-scourge", 2318, "deathknightCrimsonScourge") {}

        protected:
            std::vector<Step> Steps() const override
            {
                return std::vector<Step>(kSteps, Wait(kEveryMs));
            }

            std::vector<SpellPrint> Prints() const override
            {
                return DeathKnightPrints({
// 81136: 49 fields, fnv dffdaeac
{ 81136, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 40 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 262144 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 42 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectTriggerSpell", 81141 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 81141: 26 fields, fnv 54bf6ce8
{ 81141, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", -100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 14 }, { "eff0.EffectSpellClassMask.Flags", 262144 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 48721: 26 fields, fnv 81296252
{ 48721, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 88 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 19 }, { "eff0.EffectRadiusIndex_0", 13 }, { "eff0.ImplicitTarget_0", 18 }, { "eff0.ImplicitTarget_1", 16 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 55078: 49 fields, fnv 4d09f4ba
{ 55078, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 22 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.EffectRealPointsPerLevel", 1053407838 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 45462: 72 fields, fnv abc4dd2e
{ 45462, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectBasePoints", 125 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 100 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 64 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectTriggerSpell", 55078 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 56222: 49 fields, fnv f85d673f
{ 56222, { { "eff0.present", 1 }, { "eff0.Effect", 114 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 11 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps || !Mark(st, k, atRead) || !p || !camel)
                {
                    return;
                }
                if (atRead)
                {
                    if (k == kBoil)
                    {
                        m_boil += std::string("/") + Word(Holds(p, kFreeBoil) == 1) + "/" + U(RunicPower(*p));
                    }
                    return;
                }

                if (k == 0)
                {
                    m_staged = GiveTwoHander(*p) != NULL;
                    PutAura(p, kCrimsonScourge, p);
                    m_staged = m_staged && Holds(p, kCrimsonScourge) == 1;
                    camel->SetMaxHealth(kCamelHealth);
                    camel->SetHealth(kCamelHealth);
                }
                DropForcedProcs();
                p->Auras().RemoveAurasDueToSpell(kFreeBoil);
                if (k != kBoil)
                {
                    ForceProcs(*p, kCrimsonScourge, true);
                }

                switch (k)
                {
                    case 0:
                        White(*p, *camel);
                        break;
                    case 1:
                    {
                        Player* other = FriendCaster(CLASS_DEATH_KNIGHT);
                        m_staged = m_staged && other && Plague(*other, *camel);
                        White(*p, *camel);
                        camel->Auras().RemoveAurasDueToSpell(kBloodPlague);
                        GroupBreak(*p);
                        break;
                    }
                    case 2:
                        m_staged = m_staged && Plague(*p, *camel);
                        White(*p, *camel);
                        break;
                    case 3:
                    {
                        ReadyCast(*p, kPlagueStrike);
                        ArmStrike(*p, Combat::ForcedOutcome::Hit);
                        size_t const from = m_rec.Packets().size();
                        p->CastSpell(camel, kPlagueStrike, false);
                        p->Combat().AttackStop();
                        m_staged = m_staged && CastsSince(m_rec, from, *p, kPlagueStrike) == 1;
                        break;
                    }
                    case 4:
                    {
                        ReadyCast(*p, kDarkCommand);
                        DropForced();                   // the taunt makes no hit roll
                        size_t const from = m_rec.Packets().size();
                        p->CastSpell(camel, kDarkCommand, false);
                        p->Combat().AttackStop();
                        m_staged = m_staged && CastsSince(m_rec, from, *p, kDarkCommand) == 1;
                        break;
                    }
                    default:
                    {
                        p->CastSpell(p, kFreeBoil, true);
                        m_staged = m_staged && Holds(p, kFreeBoil) == 1;
                        ReadyAgain(*p, kBloodBoil);
                        SpendRunes(*p);
                        SetRunicPower(*p, 0);
                        DropForced();
                        Force(*p, Combat::ForcedRoll::MagicHit, Combat::ForcedOutcome::Hit);
                        size_t const from = m_rec.Packets().size();
                        p->CastSpell(p, kBloodBoil, false);
                        p->Combat().AttackStop();
                        m_boil = U(CastsSince(m_rec, from, *p, kBloodBoil));
                        break;
                    }
                }
                if (k != kBoil)
                {
                    m_held[k] = Word(Holds(p, kFreeBoil) == 1);
                    m_rec.Note("step " + U(k) + ": free Blood Boil " + m_held[k]);
                }
                DropForced();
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
                    return "INVALID(the weapon, the talent, a disease or a cast did not hold)";
                }
                std::string const value = "none=" + m_held[0] + ",other=" + m_held[1] + ",own=" + m_held[2] +
                                          ",strike=" + m_held[3] + ",taunt=" + m_held[4] + ",boil=" + m_boil;
                bool const ok = value == "none=no,other=no,own=yes,strike=yes,taunt=no,boil=1/no/0";
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "only a landed attack on a target with his own Blood Plague gives the free Blood Boil)";
            }

        private:
            static constexpr size_t kSteps = 6;
            static constexpr uint32 kBoil = 5;
            static constexpr uint32 kEveryMs = 1500;
            static constexpr uint32 kCamelHealth = 50000000;

            /// One landed white swing of his main hand at the Camel.
            void White(Player& p, Creature& camel)
            {
                DropForced();
                Force(p, Combat::ForcedRoll::WhiteSwing, Combat::ForcedOutcome::Hit);
                uint32 const before = camel.GetHealth();
                StrikeAt(p, &camel);
                m_staged = m_staged && camel.GetHealth() < before;
            }

            /// `caster`'s Blood Plague on the Camel by a triggered cast that hits; whether it holds.
            static bool Plague(Player& caster, Creature& camel)
            {
                DropForced();
                Force(caster, Combat::ForcedRoll::SpecialHit, Combat::ForcedOutcome::Hit);
                caster.CastSpell(&camel, kBloodPlague, true);
                DropForced();
                caster.Combat().AttackStop();
                return camel.Auras().GetSpellAuraHolder(kBloodPlague, caster.GetObjectGuid()) != NULL;
            }

            std::string m_held[kSteps];
            std::string m_boil;
            bool m_staged = false;
        };
    }

    void RegisterDeathKnightCrimsonScourgeScenarios(Runner& r)
    {
        r.Register(new DeathKnightCrimsonScourge());
    }
}
