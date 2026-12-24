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
 * @file ScenariosDeathKnightReaping.cpp
 * @brief The death runes of Reaping (2232).
 */

namespace Harness
{
    namespace
    {
        /// The spells the scenario stages (Spell.dbc).
        constexpr uint32 kBloodStrike = 45902;
        constexpr uint32 kFesteringStrike = 85948;
        constexpr uint32 kReaping = 56835;

        // --- 2232 --------------------------------------------------------------------------------------------------

        /**
         * S2232 `deathknight-reaping`: a two-hander, Reaping 56835. In one act, each on six ready runes: a Festering
         * Strike that hits, a Blood Strike that hits and a Blood Strike that misses; the runes after each.
         */
        class DeathKnightReaping : public DeathKnightProofScenario
        {
        public:
            DeathKnightReaping() : DeathKnightProofScenario("deathknight-reaping", 2232, "reaping") {}

        protected:
            std::vector<uint32> KitSpells() const override { return { kBloodStrike, kFesteringStrike, kReaping }; }

            std::vector<Step> Steps() const override { return { Wait(kEveryMs) }; }

            std::vector<SpellPrint> Prints() const override
            {
                return DeathKnightPrints({
// 56835: 26 fields, fnv 17737d52
{ 56835, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 226 }, { "eff0.EffectAuraPeriod", 30000 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 85948: 72 fields, fnv eab1b184
{ 85948, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectBasePoints", 248 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 150 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 77 }, { "eff2.EffectBasePoints", 6 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 45902: 72 fields, fnv e4565b32
{ 45902, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectBasePoints", 260 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 80 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 3 }, { "eff2.EffectBasePoints", 125 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 25 }, { "eff2.EffectIndex", 2 } } },
                });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps || !Mark(st, k, atRead) || atRead || !p || !camel)
                {
                    return;
                }

                m_armed = GiveTwoHander(*p) != NULL;
                m_holds = p->Auras().HasAura(kReaping);
                m_fester = Strike(*p, *camel, kFesteringStrike, Combat::ForcedOutcome::Hit);
                m_strike = Strike(*p, *camel, kBloodStrike, Combat::ForcedOutcome::Hit);
                m_miss = Strike(*p, *camel, kBloodStrike, Combat::ForcedOutcome::Miss);
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the step did not run)";
                }
                if (!m_armed || !m_holds)
                {
                    return "INVALID(the two-hander or Reaping did not hold)";
                }
                std::string const value = "fester=" + m_fester + ",strike=" + m_strike + ",miss=" + m_miss;
                return value + (value == "fester=dBUUdF,strike=dBUUFF,miss=BBUUFF" ? "(OK: " : "(BUG: ") +
                       "Reaping leaves a death rune for each rune a landed strike spent)";
            }

        private:
            static constexpr size_t kSteps = 1;
            static constexpr uint32 kEveryMs = 1500;

            /// One strike of `spell` with `hit` on six ready runes, and the runes after it.
            std::string Strike(Player& p, Creature& camel, uint32 spell, Combat::ForcedOutcome hit)
            {
                ReadyCast(p, spell);
                ArmStrike(p, hit);
                size_t const from = m_rec.Packets().size();
                p.CastSpell(&camel, spell, false);
                return CastsSince(m_rec, from, p, spell) ? RuneText(ReadRunes(p)) : "refused";
            }

            std::string m_fester;
            std::string m_strike;
            std::string m_miss;
            bool m_armed = false;
            bool m_holds = false;
        };
    }

    void RegisterDeathKnightReapingScenarios(Runner& r)
    {
        r.Register(new DeathKnightReaping());
    }
}
