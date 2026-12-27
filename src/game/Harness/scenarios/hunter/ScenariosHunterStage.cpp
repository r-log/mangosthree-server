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

#include "Harness/scenarios/hunter/HunterScenarioHelpers.h"

#include <string>
#include <vector>

/**
 * @file ScenariosHunterStage.cpp
 * @brief The scenario of the staged hunter (2570): the fixture's self-test of the tree, the focus, the ranged weapon,
 * the aspect, the pet and the passives the stage gives.
 */

namespace Harness
{
    namespace
    {
        /**
         * S2570 `hunter-stage`: a level 85 orc hunter with no talents and a Camel 25 yards ahead. One step: his primary
         * tree, focus, ranged weapon, its speed, his aspect, his pet and the passives of kPassives he knows, read as
         * the stage left them.
         *
         * `tree=<tab>,focus=<n>,ranged=<entry>,speed=<ms>,aspect=<id|none>,pet=<yes|no>,passives=<n>`. A guard, OK on
         * both trees at `tree=0,focus=100,ranged=67461,speed=3000,aspect=none,pet=no,passives=4`.
         */
        class HunterStage : public HunterProofScenario
        {
        public:
            HunterStage() : HunterProofScenario("hunter-stage", 2570, "hunterStage") {}

        protected:
            std::vector<Step> Steps() const override { return { Wait(kActMs) }; }

            std::vector<SpellPrint> Prints() const override { return HunterPrints(); }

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
                uint32 const tree = p->GetTalentMgr().PrimaryTree(p->GetTalentMgr().ActiveSpec());
                std::string aspect = "none";
                for (uint32 spell : kAspects)
                {
                    if (p->Auras().HasAura(spell))
                    {
                        aspect = std::to_string(spell);
                    }
                }
                uint32 passives = 0;
                for (uint32 spell : kPassives)
                {
                    passives += p->HasSpell(spell) ? 1u : 0u;
                }
                m_value = "tree=" + std::to_string(tree) + ",focus=" + std::to_string(FocusOf(*p)) +
                          ",ranged=" + std::to_string(HeldIn(*p, EQUIPMENT_SLOT_RANGED)) +
                          ",speed=" + std::to_string(p->GetAttackTime(RANGED_ATTACK)) + ",aspect=" + aspect +
                          ",pet=" + Word(!p->GetPetGuid().IsEmpty()) + ",passives=" + std::to_string(passives);
                m_rec.Note(m_value);
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the step did not run)";
                }
                bool const ok = m_value == "tree=0,focus=100,ranged=67461,speed=3000,aspect=none,pet=no,passives=4";
                std::string const detail = "the stage gives no tree, 100 focus, the bow, no aspect, no pet and "
                                           "the four passives";
                return m_value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kActMs = 1500;
            static constexpr size_t kSteps = 1;

            std::string m_value;
        };
    }

    void RegisterHunterStageScenarios(Runner& r)
    {
        r.Register(new HunterStage());
    }
}
