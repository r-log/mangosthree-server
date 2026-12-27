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

#ifndef MANGOS_HARNESS_SCENARIOS_ROGUE_ROGUEPARTSSCENARIO_H
#define MANGOS_HARNESS_SCENARIOS_ROGUE_ROGUEPARTSSCENARIO_H

#include "Harness/scenarios/rogue/RogueScenarioHelpers.h"
#include "entities/unit/UnitAuras.h"

#include <string>
#include <vector>

/**
 * @file RoguePartsScenario.h
 * @brief The base of a rogue scenario whose line is one `name=value` part a step, each step's act and reads made at
 * once, with what a poison scenario arms and clears.
 */

namespace Harness
{
    /// A RogueProofScenario of `steps` steps: Act gives step `k`'s part, and the joined parts are the line, OK when
    /// they are `expected`.
    class RoguePartsScenario : public RogueProofScenario
    {
    public:
        RoguePartsScenario(char const* name, int order, char const* ownCategory, size_t steps, char const* expected,
                           char const* detail)
            : RogueProofScenario(name, order, ownCategory), m_count(steps), m_expected(expected), m_detail(detail) {}

    protected:
        static constexpr uint32 kDeadlyDose = 2818;
        static constexpr uint32 kInstantHit = 8680;
        static constexpr uint32 kFullStack = 5;

        std::vector<Step> Steps() const override { return std::vector<Step>(m_count, Wait(1500)); }

        /// Step `k`'s act and reads: its part of the line.
        virtual std::string Act(uint32 k, Player& p, Creature& camel) = 0;

        void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
        {
            if (k >= m_count)
            {
                return;
            }
            Mark(st, k, atRead);
            if (atRead || !p || !camel)
            {
                return;
            }
            DropForced();
            DropForcedProcs();
            std::string const part = Act(k, *p, *camel);
            DropForced();
            DropForcedProcs();
            m_value += (m_value.empty() ? "" : ",") + part;
            m_rec.Note(part);
        }

        std::string Own(St const& st) const override
        {
            EndForced();
            if (!AllStepsRan(st, m_count))
            {
                return "BUG(a step did not run)";
            }
            return m_value + (m_value == m_expected ? "(OK: " : "(BUG: ") + m_detail + ")";
        }

        size_t LogSize() const { return m_rec.Packets().size(); }

        static std::string Part(char const* name, int64 value)
        {
            return std::string(name) + "=" + std::to_string(value);
        }

        /// `doses` doses of Deadly Poison of `caster` on `camel`, each cast without a weapon and its hit forced.
        void Dose(Player& caster, Creature& camel, uint32 doses)
        {
            camel.Auras().RemoveAurasByCasterSpell(kDeadlyDose, caster.GetObjectGuid());
            for (uint32 n = 0; n < doses; ++n)
            {
                ArmPoison(caster, Combat::ForcedOutcome::Hit);
                caster.CastSpell(&camel, kDeadlyDose, true);
            }
            DropForced();
            m_rec.Note("doses on the Camel: " + std::to_string(Doses(camel, kDeadlyDose, caster.GetObjectGuid())));
        }

        static void ClearCamel(Creature& camel)
        {
            for (uint32 spell : { 408u, 703u, 1330u, 1776u, 1833u, 1943u, 2818u, 8647u })
            {
                camel.Auras().RemoveAurasDueToSpell(spell);
            }
        }

    private:
        size_t const m_count;
        std::string const m_expected;
        std::string const m_detail;
        std::string m_value;
    };
}

#endif
