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

#include "Harness/StagedHunterPet.h"
#include "Harness/scenarios/hunter/HunterScenarioHelpers.h"

#include <string>
#include <vector>

/**
 * @file ScenariosHunterPetStage.cpp
 * @brief The scenario of the staged hunter pet (2650): the fixture's self-test of the pet's type, its power and the
 * scaling passives it is taught.
 */

namespace Harness
{
    namespace
    {
        /**
         * S2650 `hunter-pet-stage`: a level 85 orc hunter with no talents. Three steps: a cat, a bear and a bird of
         * prey of level 85, each built at its step's act, read once and ended at its read: its type, its power and how
         * many of "Hunter Pet Scaling 01" to "05" it holds.
         *
         * `cat=<type>:<power>:<n>,bear=...,bird=...`. A guard, OK on both trees at
         * `cat=hunter:focus:5,bear=hunter:focus:5,bird=hunter:focus:5`.
         */
        class HunterPetStage : public StagedHunterPetScenario
        {
        public:
            HunterPetStage() : StagedHunterPetScenario("hunter-pet-stage", 2650, "hunterPetStage") {}

        protected:
            std::vector<Step> Steps() const override { return { Wait(kActMs), Wait(kActMs), Wait(kActMs) }; }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = HunterPrints();
                for (uint32 family : Families())
                {
                    AppendPetPrints(prints, family);
                }
                return prints;
            }

            void ReadOwn(St& /*st*/, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                if (k >= kSteps || !p)
                {
                    return;
                }
                if (!atRead)
                {
                    PetPlan plan;
                    plan.family = Families()[k];
                    BuildHunterPet(*p, plan);
                    return;
                }
                Pet* pet = PetOf(*p);
                if (!pet)
                {
                    return;
                }
                std::string const type = pet->getPetType() == HUNTER_PET ? "hunter" : "other";
                std::string const power = pet->GetPowerType() == POWER_FOCUS ? "focus" : "other";
                m_values[k] = type + ":" + power + ":" + std::to_string(ReadPet(*pet).scaling);
                m_rec.Note(std::string(kNames[k]) + "=" + m_values[k]);
                EndPet(*p);
            }

            std::string Own(St const& /*st*/) const override
            {
                EndForced();
                std::string value;
                bool ok = true;
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    if (m_values[k].empty())
                    {
                        return std::string("BUG(no ") + kNames[k] + " was built and read)";
                    }
                    value += (k ? "," : "") + std::string(kNames[k]) + "=" + m_values[k];
                    ok = ok && m_values[k] == "hunter:focus:5";
                }
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "each pet is a hunter's, holds focus and the five scaling passives)";
            }

        private:
            static constexpr uint32 kActMs = 1500;
            static constexpr uint32 kSteps = 3;
            static constexpr char const* kNames[kSteps] = { "cat", "bear", "bird" };

            static std::vector<uint32> Families()
            {
                return { uint32(FAMILY_CAT), uint32(FAMILY_BEAR), uint32(FAMILY_BIRD_OF_PREY) };
            }

            std::string m_values[kSteps];
        };
    }

    void RegisterHunterPetStageScenarios(Runner& r)
    {
        r.Register(new HunterPetStage());
    }
}
