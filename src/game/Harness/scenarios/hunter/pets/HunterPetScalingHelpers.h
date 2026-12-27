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

#ifndef MANGOS_HARNESS_SCENARIOS_HUNTER_PETS_HUNTERPETSCALINGHELPERS_H
#define MANGOS_HARNESS_SCENARIOS_HUNTER_PETS_HUNTERPETSCALINGHELPERS_H

#include "Harness/StagedHunterPet.h"
#include "Harness/scenarios/hunter/HunterScenarioHelpers.h"

#include <string>
#include <vector>

/**
 * @file HunterPetScalingHelpers.h
 * @brief The base the scenarios of what a hunter's pet takes of its owner share: a cat built at the first step.
 */

namespace Harness
{
    /**
     * What these scenarios share: a level 85 orc hunter with no talents and a cat built at the first step
     * (BuildHunterPet). Every step is a wait in which the pet follows its owner at its updates; the scenario's act
     * comes first (Act), its read last (Read). The pet is ended at the last read.
     */
    class CatScenario : public StagedHunterPetScenario
    {
    public:
        CatScenario(char const* name, int order, char const* ownCategory)
            : StagedHunterPetScenario(name, order, ownCategory) {}

    protected:
        std::vector<Step> Steps() const override { return std::vector<Step>(StepCount(), Wait(kActMs)); }

        std::vector<SpellPrint> Prints() const override
        {
            std::vector<SpellPrint> prints = HunterPrints(Extras());
            AppendPetPrints(prints, FAMILY_CAT);
            return prints;
        }

        /// The scenario's own prints besides the hunter's and the cat's.
        virtual std::vector<SpellPrint> Extras() const { return std::vector<SpellPrint>(); }
        virtual uint32 StepCount() const = 0;
        virtual void Act(uint32 k, Player& p, Pet& pet) = 0;
        virtual void Read(uint32 k, Player& p, Pet& pet) = 0;

        void ReadOwn(St& /*st*/, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
        {
            if (k >= StepCount() || !p)
            {
                return;
            }
            if (k == 0 && !atRead)
            {
                PetPlan plan;
                BuildHunterPet(*p, plan);
            }
            Pet* pet = PetOf(*p);
            if (!pet)
            {
                return;
            }
            if (!atRead)
            {
                Act(k, *p, *pet);
                return;
            }
            Read(k, *p, *pet);
            ++m_read;
            if (k + 1 == StepCount())
            {
                EndPet(*p);
            }
        }

        std::string Own(St const& /*st*/) const override
        {
            EndForced();
            if (m_read != StepCount())
            {
                return "BUG(not every step had a pet and was read)";
            }
            return Verdict();
        }

        /// The scenario's line once every step was read.
        virtual std::string Verdict() const = 0;

        /// `line` with OK or BUG after it, as it equals `expected` or not.
        static std::string Judge(std::string const& line, std::string const& expected, char const* detail)
        {
            return line + (line == expected ? "(OK: " : "(BUG: ") + detail + ")";
        }

        static constexpr uint32 kActMs = 1500;

    private:
        uint32 m_read = 0;
    };
}

#endif
