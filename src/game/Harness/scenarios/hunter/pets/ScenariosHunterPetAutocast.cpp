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
 * @file ScenariosHunterPetAutocast.cpp
 * @brief The autocast of the hunter pet's Basic Attacks: the state a new pet has (2674) and what its own AI casts
 * (2675).
 */

namespace Harness
{
    namespace
    {
        /// The packet readers of the hunter proof scenarios, for a pet's casts.
        struct PetCasts : HunterProofScenario
        {
            using HunterProofScenario::CastsSince;
        };

        /**
         * S2674 `hunter-pet-autocast-default`: a cat, a wolf and a gorilla of level 85, newly made: the autocast state
         * of the cat's Claw 16827 and Growl 2649, the wolf's Bite 17253 and the gorilla's Smack 49966. Growl is a guard.
         *
         * `claw=<on|off|none>,bite=<>,smack=<>,growl=<>`. BUG at `claw=off,bite=off,smack=off,growl=off`; OK at
         * `claw=on,bite=on,smack=on,growl=off`.
         */
        class HunterPetAutocastDefault : public StagedHunterPetScenario
        {
        public:
            HunterPetAutocastDefault()
                : StagedHunterPetScenario("hunter-pet-autocast-default", 2674, "hunterPetAutocastDefault") {}

        protected:
            std::vector<Step> Steps() const override { return { Wait(kActMs), Wait(kActMs), Wait(kActMs) }; }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = HunterPrints();
                for (uint32 family : { uint32(FAMILY_CAT), uint32(FAMILY_WOLF), uint32(FAMILY_GORILLA) })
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
                    static uint32 const families[kSteps] = { FAMILY_CAT, FAMILY_WOLF, FAMILY_GORILLA };
                    PetPlan plan;
                    plan.family = families[k];
                    BuildHunterPet(*p, plan);
                    return;
                }
                Pet* pet = PetOf(*p);
                if (!pet)
                {
                    return;
                }
                static uint32 const spells[kSteps] = { 16827, 17253, 49966 };
                m_words[k] = State(*pet, spells[k]);
                if (k == 0)
                {
                    m_growl = State(*pet, 2649);
                }
                EndPet(*p);
            }

            std::string Own(St const& /*st*/) const override
            {
                EndForced();
                if (m_words[0].empty() || m_words[1].empty() || m_words[2].empty())
                {
                    return "BUG(not every pet was built and read)";
                }
                std::string const value = "claw=" + m_words[0] + ",bite=" + m_words[1] + ",smack=" + m_words[2] +
                                          ",growl=" + m_growl;
                bool const ok = value == "claw=on,bite=on,smack=on,growl=off";
                return value + (ok ? "(OK: " : "(BUG: ") + "the Basic Attacks start on autocast, Growl does not)";
            }

        private:
            static constexpr uint32 kActMs = 1500;
            static constexpr uint32 kSteps = 3;

            static std::string State(Pet const& pet, uint32 spell)
            {
                PetSpellMap::const_iterator const found = pet.m_spells.find(spell);
                if (found == pet.m_spells.end())
                {
                    return "none";
                }
                return found->second.active == ACT_ENABLED ? "on" : "off";
            }

            std::string m_words[kSteps];
            std::string m_growl;
        };

        /**
         * S2675 `hunter-pet-autocast-live`: a wolf with its own AI, 100 focus, 3 yards from a Camel, told to attack, its
         * Bites counted over 20 s. A Bite costs 25 and waits 3 s; focus comes back at 5 a second: 100 + 100 focus pay
         * for 8, the 3 s cooldown allows 7. That cooldown runs on the system clock, which the stepped world does not
         * move, so each step of 3 s begins by taking it off.
         *
         * `bites=<n>`. BUG at `bites=0` (Bite is not on autocast); OK at 6 or 7.
         */
        class HunterPetAutocastLive : public StagedHunterPetScenario
        {
        public:
            HunterPetAutocastLive()
                : StagedHunterPetScenario("hunter-pet-autocast-live", 2675, "hunterPetAutocastLive") {}

        protected:
            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps(kBiteSteps - 1, Wait(kCooldownMs));
                steps.push_back(WaitRead(kCooldownMs, 2000));
                return steps;
            }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = HunterPrints();
                AppendPetPrints(prints, FAMILY_WOLF);
                return prints;
            }

            void ReadOwn(St& /*st*/, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                Pet* const out = p ? PetOf(*p) : NULL;
                if (k && !atRead && out)
                {
                    out->m_CreatureSpellCooldowns.clear();
                    return;
                }
                if (k != (atRead ? kBiteSteps - 1 : 0) || !p || !camel)
                {
                    return;
                }
                if (atRead)
                {
                    if (Pet* pet = out)
                    {
                        m_bites = int64(PetCasts::CastsSince(m_rec, m_from, *pet, 17253));
                        m_rec.Note("Bites in 20 s: " + std::to_string(m_bites));
                        EndPet(*p);
                    }
                    return;
                }
                PetPlan plan;
                plan.family = FAMILY_WOLF;
                plan.keepAI = true;
                plan.x = 22.0f;
                if (Pet* pet = BuildHunterPet(*p, plan))
                {
                    camel->SetMaxHealth(1000000);
                    camel->SetHealth(1000000);
                    m_from = m_rec.Packets().size();
                    pet->AI()->AttackStart(camel);
                }
            }

            std::string Own(St const& /*st*/) const override
            {
                EndForced();
                if (m_bites < 0)
                {
                    return "BUG(the wolf was not built and read)";
                }
                bool const ok = m_bites == 6 || m_bites == 7;
                return "bites=" + std::to_string(m_bites) + (ok ? "(OK: " : "(BUG: ") +
                       "the wolf's own AI bites as its focus and cooldown allow)";
            }

        private:
            static constexpr uint32 kBiteSteps = 7;
            static constexpr uint32 kCooldownMs = 3000;

            size_t m_from = 0;
            int64 m_bites = -1;
        };
    }

    void RegisterHunterPetAutocastScenarios(Runner& r)
    {
        r.Register(new HunterPetAutocastDefault());
        r.Register(new HunterPetAutocastLive());
    }
}
