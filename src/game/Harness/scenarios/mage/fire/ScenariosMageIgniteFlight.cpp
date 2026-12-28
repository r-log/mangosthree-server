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

#include "Harness/scenarios/mage/MageScenarioHelpers.h"

#include <string>
#include <utility>
#include <vector>

#include "combat/SpellBonus.h"

/**
 * @file ScenariosMageIgniteFlight.cpp
 * @brief Which damage-taken multiplier Ignite takes its hit back by, when a debuff lands while the bolt flies (3575).
 */

namespace Harness
{
    using namespace MageScenarios;

    namespace
    {
        /**
         * S3575 `mage-ignite-flight`: a staged Fire mage with Ignite 3 (12846) and a Camel. One step, by call: a
         * triggered Fireball (133) that crits, its damage reckoned at the cast, and at once Curse of the Elements
         * (1490, +8% damage taken) on the Camel, so it lands before the bolt. The health the hit takes and Ignite's
         * tick are read.
         *
         * `igniteflight=hit=<health the Fireball took>,tick=<Ignite's tick before mastery>,want=<40% of the hit over
         * 2 ticks>`. OK when tick is want; BUG when the hit was divided by the curse the hit never took.
         */
        class MageIgniteFlight : public MageFireProofScenario
        {
        public:
            MageIgniteFlight() : MageFireProofScenario("mage-ignite-flight", 3575, "igniteFlight") {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return { { 10531, 2 }, { 10523, 1 }, { 10529, 2 }, { 11434, 2 } };
            }

            std::vector<Step> Steps() const override
            {
                Step step = WaitRead(kStepMs, kReadMs);
                step.crit = true;
                return { step };
            }

            std::vector<SpellPrint> Prints() const override
            {
                return ProofPrints({
                    // 133: 26 fields, fnv 81dba6e7
                    { 133, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 13 }, { "eff0.EffectBonusCoefficient", 1067332927 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 9 }, { "eff0.EffectRealPointsPerLevel", 1058642330 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 12846: 26 fields, fnv 378f106d
                    { 12846, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 40 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 12654: 49 fields, fnv ac3e5e56
                    { 12654, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 2000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 1490: 72 fields, fnv 4bc3085d
                    { 1490, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 22 }, { "eff0.EffectBasePoints", -45 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 126 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 87 }, { "eff1.EffectBasePoints", 8 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 126 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 226 }, { "eff2.EffectAuraPeriod", 2000 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
                });
            }

            void ReadOwn(St& /*st*/, uint32 k, bool atRead, Player* p, Creature* target) override
            {
                if (k != 0)
                {
                    return;
                }
                if (!atRead)
                {
                    m_before = target->GetHealth();
                    p->CastSpell(p, kPrecision, true);
                    // a step that only waits gets no crit aura from the base: put on here, for the bolt's roll
                    int32 points = kCritAuraPoints;
                    p->CastCustomSpell(p, kCritAura, &points, NULL, NULL, true);
                    p->CastSpell(target, kFireball, true);
                    p->CastSpell(target, kCurse, true);
                    m_cursed = target->Auras().HasAura(kCurse) && target->GetHealth() == m_before;
                    return;
                }
                m_hit = m_before - target->GetHealth();
                Aura const* const ignite = target->Auras().GetAura(kIgnite, EFFECT_INDEX_0);
                m_tick = ignite ? ignite->GetTickAmountBeforeDone() : 0;
                m_rec.Note("the curse on the Camel before the bolt landed: " + std::string(m_cursed ? "yes" : "no") +
                           "; the Fireball took " + std::to_string(m_hit) + "; Ignite's tick " + std::to_string(m_tick));
            }

            std::string Own(St const& st) const override
            {
                int32 const want = Combat::DotShareTick(float(m_hit), 40, 2);
                std::string const line = "igniteflight=hit=" + std::to_string(m_hit) + ",tick=" + std::to_string(m_tick) +
                                         ",want=" + std::to_string(want);
                bool const ok = st.steps.size() == 1 && m_cursed && want > 0 && m_tick == want;
                return line + (ok ? "(OK: " : "(BUG: ") + "Ignite takes the hit back by the multiplier the hit took)";
            }

        private:
            static constexpr uint32 kFireball = 133;
            static constexpr uint32 kIgnite = 12654;
            static constexpr uint32 kCurse = 1490;
            static constexpr uint32 kStepMs = 3000;
            static constexpr uint32 kReadMs = 1500;

            uint32 m_before = 0;
            uint32 m_hit = 0;
            int32 m_tick = 0;
            bool m_cursed = false;
        };
    }

    void RegisterMageIgniteFlightScenarios(Runner& r)
    {
        r.Register(new MageIgniteFlight());
    }
}
