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

#include "Harness/scenarios/hunter/pets/HunterPetProcHelpers.h"

#include <string>
#include <vector>

/**
 * @file ScenariosHunterNewPet.cpp
 * @brief A hunter's new pet against the same pet summoned again (3051).
 */

namespace Harness
{
    namespace
    {
        /**
         * S3051 `hunter-new-pet-scaling`: a level 85 orc hunter casts Summon Pet 79597. The pet's maximum health,
         * attack power, armor and held scaling passives are read, and whether it is at full health; it is dismissed,
         * loaded from its row and read again.
         *
         * `health=<made>/<again>,power=<>/<>,armor=<>/<>,scaling=<>/<>,full=<yes|no>/<yes|no>`. OK when each pair is
         * equal, five passives are held and both are at full health. A guard: the server teaches the new pet before it
         * is on the map, as it does a loaded one.
         */
        class HunterNewPetScaling : public StagedHunterPetScenario
        {
        public:
            HunterNewPetScaling() : StagedHunterPetScenario("hunter-new-pet-scaling", 3051, "hunterNewPetScaling") {}

        protected:
            std::vector<Step> Steps() const override { return std::vector<Step>(4, Wait(kActMs)); }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = HunterPrints({
// 79597: 26 fields, fnv cb740d0f
{ 79597, { { "eff0.present", 1 }, { "eff0.Effect", 153 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 42717 }, { "eff0.ImplicitTarget_0", 25 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                });
                AppendPetPrints(prints, FAMILY_WOLF);
                return prints;
            }

            void ReadOwn(St& /*st*/, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                if (atRead || !p || k >= 4)
                {
                    return;
                }
                if (k == 0)
                {
                    p->CastSpell(p, kSummonPet, true);
                    return;
                }
                if (k == 2)
                {
                    Pet* loaded = new Pet;
                    if (!loaded->LoadPetFromDB(p, 0, 0, true))
                    {
                        delete loaded;
                        m_rec.Note("the new pet did not load from its row");
                    }
                    return;
                }
                Pet* pet = PetOf(*p);
                if (!pet)
                {
                    return;
                }
                Reading& read = k == 1 ? m_made : m_again;
                read.pet = ReadPet(*pet);
                read.full = pet->GetHealth() == pet->GetMaxHealth();
                read.taken = true;
                if (k == 1)
                {
                    pet->Unsummon(PET_SAVE_AS_CURRENT, p);
                }
                else
                {
                    EndSavedPet(*p);
                }
            }

            std::string Own(St const& /*st*/) const override
            {
                EndForced();
                if (!m_made.taken || !m_again.taken)
                {
                    return "BUG(the new pet and the loaded one were not both read)";
                }
                std::string const value =
                    "health=" + Pair(m_made.pet.maxHealth, m_again.pet.maxHealth) +
                    ",power=" + Pair(m_made.pet.attackPower, m_again.pet.attackPower) +
                    ",armor=" + Pair(m_made.pet.armor, m_again.pet.armor) +
                    ",scaling=" + Pair(m_made.pet.scaling, m_again.pet.scaling) +
                    ",full=" + (m_made.full ? "yes" : "no") + "/" + (m_again.full ? "yes" : "no");
                bool const ok = m_made.pet.maxHealth == m_again.pet.maxHealth &&
                                m_made.pet.attackPower == m_again.pet.attackPower &&
                                m_made.pet.armor == m_again.pet.armor && m_made.pet.scaling == 5 &&
                                m_again.pet.scaling == 5 && m_made.full && m_again.full;
                return value + (ok ? "(OK: " : "(BUG: ") + "a new pet has what it has when summoned again)";
            }

        private:
            static constexpr uint32 kActMs = 1500;
            static constexpr uint32 kSummonPet = 79597;

            struct Reading
            {
                PetRead pet;
                bool full = false;
                bool taken = false;
            };

            template <typename T>
            static std::string Pair(T made, T again)
            {
                return std::to_string(made) + "/" + std::to_string(again);
            }

            Reading m_made;
            Reading m_again;
        };
    }

    void RegisterHunterNewPetScenarios(Runner& r)
    {
        r.Register(new HunterNewPetScaling());
    }
}
