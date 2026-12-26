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

#include "Harness/scenarios/druid/DruidScenarioHelpers.h"

#include <string>
#include <vector>

/**
 * @file ScenariosDruidStage.cpp
 * @brief The scenario of the staged druid (2370): the fixture's self-test of the form, the powers, the combo points and
 * the gear the stage gives.
 */

namespace Harness
{
    namespace
    {
        /**
         * S2370 `druid-stage`: a level 85 night elf druid with no talents and a Camel three yards ahead. One step: his
         * form, primary tree, rage and energy read as the stage left them, then Cat, Bear and Travel Form entered one
         * after another, three combo points set on the Camel and the polearm taken in his main hand.
         *
         * `form=<name>,tree=<tab>,forms=<entered>,rage=<tenths>,energy=<n>,combo=<n>,twohander=<yes|no>`. A guard, OK
         * on both trees at `form=caster,tree=0,forms=cat+bear+travel,rage=0,energy=100,combo=3,twohander=yes`.
         */
        class DruidStage : public DruidProofScenario
        {
        public:
            DruidStage() : DruidProofScenario("druid-stage", 2370, "druidStage") {}

        protected:
            std::vector<Step> Steps() const override { return { Wait(kActMs) }; }

            std::vector<SpellPrint> Prints() const override { return DruidPrints(); }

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
                std::string const form = FormOf(*p);
                uint32 const tree = p->GetTalentMgr().PrimaryTree(p->GetTalentMgr().ActiveSpec());
                uint32 const rage = p->GetPower(POWER_RAGE);
                uint32 const energy = p->GetPower(POWER_ENERGY);
                std::string forms;
                for (uint32 spell : { kCat, kBear, kTravel })
                {
                    if (EnterForm(*p, spell))
                    {
                        forms += (forms.empty() ? "" : "+") + FormOf(*p);
                    }
                }
                EnterForm(*p, 0);
                uint32 const combo = SetCombo(*p, *camel, 3);
                bool const polearm = GiveWeapon(*p, kPolearm) != NULL;
                m_value = "form=" + form + ",tree=" + std::to_string(tree) + ",forms=" +
                          (forms.empty() ? std::string("none") : forms) + ",rage=" + std::to_string(rage) +
                          ",energy=" + std::to_string(energy) + ",combo=" + std::to_string(combo) +
                          ",twohander=" + Word(polearm);
                m_rec.Note(m_value);
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the step did not run)";
                }
                bool const ok = m_value == "form=caster,tree=0,forms=cat+bear+travel,rage=0,energy=100,combo=3,"
                                           "twohander=yes";
                std::string const detail = "the stage leaves him in caster form with no tree, no rage and full energy; "
                                           "the three forms, the combo points and the polearm hold";
                return m_value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kActMs = 1500;
            static constexpr size_t kSteps = 1;

            std::string m_value;
        };
    }

    void RegisterDruidStageScenarios(Runner& r)
    {
        r.Register(new DruidStage());
    }
}
