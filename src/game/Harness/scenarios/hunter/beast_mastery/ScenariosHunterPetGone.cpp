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

#include "Harness/scenarios/hunter/beast_mastery/HunterBeastHelpers.h"

#include <string>
#include <vector>

/**
 * @file ScenariosHunterPetGone.cpp
 * @brief The Beast Within when Bestial Wrath's pet is dismissed (3050).
 */

namespace Harness
{
    namespace
    {
        /**
         * S3050 `hunter-beast-within-pet-gone`: a Beast Mastery hunter with Bestial Wrath (19574) and The Beast Within
         * (34692) and a wolf. He casts Bestial Wrath and dismisses the wolf (saved in its slot), then loads it again.
         * `cast=<wrath on the wolf>/<34471 on him>,gone=<34471 after the wolf left>,back=<19574 on the loaded
         * wolf>/<34471 on him>`. BUG on master `cast=yes/yes,gone=yes,back=no/yes`; OK
         * `cast=yes/yes,gone=no,back=no/no`.
         */
        class HunterBeastWithinPetGone : public BeastScenario
        {
        public:
            HunterBeastWithinPetGone()
                : BeastScenario("hunter-beast-within-pet-gone", 3050, "hunterBeastWithinPetGone") {}

        protected:
            std::vector<uint32> BeastTalents() const override { return { kWrath, kWithinTalent }; }

            std::vector<SpellPrint> Prints() const override { return BeastPrints(FAMILY_WOLF, {}); }

            uint32 StepCount() const override { return 3; }

            void ReadOwn(St& /*st*/, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                if (atRead || !p || k >= 3)
                {
                    return;
                }
                if (k == 0)
                {
                    BuildHunterPet(*p, PetPlanOfWolf());
                }
                else if (k == 1)
                {
                    Pet* pet = PetOf(*p);
                    if (!pet)
                    {
                        return;
                    }
                    ReadyAgain(*p, kWrath);
                    SetFocus(*p, 100);
                    p->CastSpell(p, kWrath, false);
                    m_line = std::string("cast=") + YesNo(pet->Auras().HasAura(kWrath)) + "/" +
                             YesNo(p->Auras().HasAura(kWithin));
                    pet->Unsummon(PET_SAVE_AS_CURRENT, p);
                    m_line += std::string(",gone=") + YesNo(p->Auras().HasAura(kWithin));
                    m_dismissed = true;
                }
                else if (m_dismissed)
                {
                    Pet* pet = new Pet;
                    if (!pet->LoadPetFromDB(p, 0, 0, true))
                    {
                        delete pet;
                        m_rec.Note("the wolf did not load from its row");
                        return;
                    }
                    m_line += std::string(",back=") + YesNo(pet->Auras().HasAura(kWrath)) + "/" +
                              YesNo(p->Auras().HasAura(kWithin));
                    m_rec.Note(m_line);
                    m_loaded = true;
                    p->Auras().RemoveAurasDueToSpell(kWithin);
                    EndSavedPet(*p);
                }
            }

            std::string Own(St const& /*st*/) const override
            {
                EndForced();
                if (!m_loaded)
                {
                    return m_line + "(BUG: the wolf was not dismissed and loaded)";
                }
                return Judged(m_line, "cast=yes/yes,gone=no,back=no/no",
                              "The Beast Within ends with the pet, and neither comes back with it");
            }

        private:
            static constexpr uint32 kWrath = 19574;
            static constexpr uint32 kWithinTalent = 34692;
            static constexpr uint32 kWithin = 34471;

            static PetPlan PetPlanOfWolf()
            {
                PetPlan plan;
                plan.family = FAMILY_WOLF;
                return plan;
            }

            static char const* YesNo(bool value) { return value ? "yes" : "no"; }

            std::string m_line;
            bool m_dismissed = false;
            bool m_loaded = false;
        };
    }

    void RegisterHunterPetGoneScenarios(Runner& r)
    {
        r.Register(new HunterBeastWithinPetGone());
    }
}
