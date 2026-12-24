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

#include <cmath>
#include <string>
#include <vector>

/**
 * @file ScenariosDeathKnightBloodBoil.cpp
 * @brief The scenario of Blood Boil on a diseased target (2264).
 */

namespace Harness
{
    namespace
    {
        /**
         * S2264 `deathknight-blood-boil`: his attack power staged to 10000, Blood Boil cast eight times at the clean
         * Camel and eight times with a disease of his on it; `extra` is the difference of the means.
         *
         * OK within 10 of 95 + 0.035 attack power (445 at 10000).
         */
        class DeathKnightBloodBoil : public DeathKnightProofScenario
        {
        public:
            DeathKnightBloodBoil()
                : DeathKnightProofScenario("deathknight-blood-boil", 2264, "deathknightBloodBoil") {}

        protected:
            std::vector<Step> Steps() const override { return { Wait(kActMs) }; }

            std::vector<SpellPrint> Prints() const override
            {
                return DeathKnightPrints({
// 48721: 26 fields, fnv 81296252
{ 48721, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 88 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 19 }, { "eff0.EffectRadiusIndex_0", 13 }, { "eff0.ImplicitTarget_0", 18 }, { "eff0.ImplicitTarget_1", 16 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 55078: 49 fields, fnv 4d09f4ba
{ 55078, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 22 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.EffectRealPointsPerLevel", 1053407838 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 55095: 49 fields, fnv 2afaf84b
{ 55095, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 22 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.EffectRealPointsPerLevel", 1050924810 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 342 }, { "eff1.EffectBasePoints", -20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMechanic", 8 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                });
            }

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
                p->HandleStatModifier(UNIT_MOD_ATTACK_POWER, TOTAL_VALUE,
                                      float(kAttackPower) - p->GetTotalAttackPowerValue(BASE_ATTACK), true);
                m_attackPower = p->GetTotalAttackPowerValue(BASE_ATTACK);

                camel->Auras().RemoveAurasDueToSpell(kBloodPlague);
                int64 clean = 0;
                for (uint32 n = 0; n < kCasts; ++n)
                {
                    clean += Boil(*p, *camel);
                }
                DropForced();
                Force(*p, Combat::ForcedRoll::SpecialHit, Combat::ForcedOutcome::Hit);
                p->CastSpell(camel, kBloodPlague, true);
                DropForced();
                m_held = camel->Auras().GetSpellAuraHolder(kBloodPlague, p->GetObjectGuid()) != NULL;
                int64 diseased = 0;
                for (uint32 n = 0; n < kCasts; ++n)
                {
                    diseased += Boil(*p, *camel);
                }
                camel->Auras().RemoveAurasDueToSpell(kBloodPlague);
                m_extra = int64(std::lround(double(diseased - clean) / kCasts));
                m_rec.Note("attack power " + std::to_string(int64(m_attackPower)) + ", Blood Boil clean " +
                           std::to_string(clean) + " and diseased " + std::to_string(diseased) + " over " +
                           U(kCasts) + " casts each");
                m_done = true;
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps) || !m_done)
                {
                    return "BUG(the step did not run)";
                }
                if (!m_held)
                {
                    return "INVALID(his Blood Plague did not stand on the Camel)";
                }
                std::string const value = "extra=" + std::to_string(m_extra);
                int64 const wanted = int64(std::lround(95.0f + 0.035f * m_attackPower));
                bool const ok = m_extra >= wanted - 10 && m_extra <= wanted + 10;
                std::string const detail = "a diseased target takes 95 and 0.035 attack power more";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kBloodBoil = 48721;
            static constexpr uint32 kBloodPlague = 55078;
            static constexpr uint32 kAttackPower = 10000;
            static constexpr uint32 kCasts = 8;
            static constexpr uint32 kActMs = 1500;
            static constexpr uint32 kCamelHealth = 50000000;
            static constexpr size_t kSteps = 1;

            /// One Blood Boil of his around him, with no crit and no resist: what the Camel lost.
            static int64 Boil(Player& p, Creature& camel)
            {
                camel.SetMaxHealth(kCamelHealth);
                camel.SetHealth(kCamelHealth);
                ReadyCast(p, kBloodBoil);
                DropForced();
                Force(p, Combat::ForcedRoll::MagicHit, Combat::ForcedOutcome::Hit);
                Force(p, Combat::ForcedRoll::SpecialCrit, Combat::ForcedOutcome::Hit);
                Force(p, Combat::ForcedRoll::PartialResist, Combat::ForcedOutcome::Hit);
                p.CastSpell(&p, kBloodBoil, true);
                DropForced();
                p.Combat().AttackStop();
                return int64(kCamelHealth) - int64(camel.GetHealth());
            }

            float m_attackPower = 0.0f;
            int64 m_extra = -1;
            bool m_held = false;
            bool m_done = false;
        };
    }

    void RegisterDeathKnightBloodBoilScenarios(Runner& r)
    {
        r.Register(new DeathKnightBloodBoil());
    }
}
