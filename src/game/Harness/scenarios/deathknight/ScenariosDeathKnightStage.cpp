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
 * @file ScenariosDeathKnightStage.cpp
 * @brief The scenario of the staged death knight (2220): the fixture's self-test of the runes, the runic power, the
 * presence and the gear the stage gives.
 */

namespace Harness
{
    namespace
    {
        /**
         * S2220 `deathknight-stage`: a level 85 human death knight with no talents and a Camel three yards ahead. One
         * step (at 0.3 s): his runes (RuneText), runic power and presences read as the stage left them, then each gear
         * set equipped (a two-hander, a one-hander in each hand).
         *
         * `runes=<six letters>,power=<tenths>,presence=<held>,two=<held>,dual=<held>`. A guard, OK on both trees at
         * `runes=BBUUFF,power=0,presence=none,two=yes,dual=yes`.
         */
        class DeathKnightStage : public DeathKnightProofScenario
        {
        public:
            DeathKnightStage() : DeathKnightProofScenario("deathknight-stage", 2220, "fixture") {}

        protected:
            std::vector<Step> Steps() const override { return { Wait(kActMs) }; }

            std::vector<SpellPrint> Prints() const override { return DeathKnightPrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (atRead || !p)
                {
                    return;
                }
                RuneRead const runes = ReadRunes(*p);
                m_runes = RuneText(runes);
                m_power = RunicPower(*p);
                m_presence = PresencesOf(*p);
                m_two = GiveTwoHander(*p) != NULL;
                m_dual = GiveDualWield(*p);
                m_rec.Note("runes " + m_runes + ", runic power " + U(m_power) + ", presence " + m_presence +
                           ", two-hander " + Word(m_two) + ", dual wield " + Word(m_dual));
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the step did not run)";
                }
                std::string const value = "runes=" + m_runes + ",power=" + std::to_string(m_power) + ",presence=" +
                                          m_presence + ",two=" + Word(m_two) + ",dual=" + Word(m_dual);
                bool const ok = m_runes == "BBUUFF" && m_power == 0 && m_presence == "none" && m_two && m_dual;
                std::string const detail = "the stage leaves six ready runes at their base types, no runic power and "
                                           "no presence, and both gear sets hold";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kActMs = 1500;
            static constexpr size_t kSteps = 1;

            std::string m_runes;
            std::string m_presence;
            uint32 m_power = 0;
            bool m_two = false;
            bool m_dual = false;
        };
    }

    void RegisterDeathKnightStageScenarios(Runner& r)
    {
        r.Register(new DeathKnightStage());
    }
}
