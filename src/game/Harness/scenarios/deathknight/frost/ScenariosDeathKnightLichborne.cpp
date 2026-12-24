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
 * @file ScenariosDeathKnightLichborne.cpp
 * @brief The scenario of Lichborne (2244): 50397, which makes him undead, comes with Lichborne and ends with it.
 */

namespace Harness
{
    namespace
    {
        /**
         * S2244 `deathknight-lichborne`: Lichborne (49039) cast at himself, triggered, then taken off.
         *
         * `on=<50397 held with it>,off=<50397 gone after it>`; OK `on=yes,off=yes`.
         */
        class DeathKnightLichborne : public DeathKnightProofScenario
        {
        public:
            DeathKnightLichborne() : DeathKnightProofScenario("deathknight-lichborne", 2244, "lichborne") {}

        protected:
            std::vector<Step> Steps() const override { return { Wait(kActMs) }; }

            std::vector<SpellPrint> Prints() const override
            {
                return DeathKnightPrints({
// 49039: 72 fields, fnv eb94fa47
{ 49039, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 77 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 77 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 5 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 77 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 10 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 50397: 49 fields, fnv d5057d82
{ 50397, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 36 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 25 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                Mark(st, k, atRead);
                if (k != 0 || atRead || !p)
                {
                    return;
                }
                ReadyAgain(*p, kLichborne);
                p->CastSpell(p, kLichborne, true);
                m_on = p->Auras().HasAura(kLichborne) && p->Auras().HasAura(kUndead);
                p->Auras().RemoveAurasDueToSpell(kLichborne);
                m_off = !p->Auras().HasAura(kUndead);
                m_rec.Note(std::string("on ") + Word(m_on) + ", off " + Word(m_off));
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, 1))
                {
                    return "BUG(the step did not run)";
                }
                std::string const value = std::string("on=") + Word(m_on) + ",off=" + Word(m_off);
                return value + (m_on && m_off ? "(OK: " : "(BUG: ") +
                       "he is undead while Lichborne lasts and no longer)";
            }

        private:
            static constexpr uint32 kActMs = 1500;
            static constexpr uint32 kLichborne = 49039;
            static constexpr uint32 kUndead = 50397;

            bool m_on = false;
            bool m_off = false;
        };
    }

    void RegisterDeathKnightLichborneScenarios(Runner& r)
    {
        r.Register(new DeathKnightLichborne());
    }
}
