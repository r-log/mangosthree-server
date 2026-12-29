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

#include "Harness/StagedCasterScenario.h"
#include "Harness/scenarios/mage/MageScenarioHelpers.h"
#include "entities/creature/Pet.h"
#include "entities/unit/UnitAuras.h"

#include <string>
#include <vector>

/**
 * @file ScenariosPetDefensive.cpp
 * @brief A Defensive pet and an enemy whose spell only damages its owner, driven with a mage's Water Elemental (3873).
 */

namespace Harness
{
    using namespace MageScenarios;

    namespace
    {
        /**
         * S3873 `engine-pet-defensive-direct`: a staged Frost mage with his Water Elemental on Defensive. A Camel casts
         * Fire Blast (2136, direct damage and no aura) at him by call; it never swings. The pet's victim is read three
         * seconds later.
         *
         * `directhit`: `victim=<the pet's victim>,swings=<units that attack him>`. OK at `victim=A,swings=0`.
         */
        class EnginePetDefensiveDirect : public MageFrostPetScenario
        {
        public:
            EnginePetDefensiveDirect() : MageFrostPetScenario("engine-pet-defensive-direct", 3873, "directhit") {}

        protected:
            bool TakesDamage() const override { return true; }

            std::vector<Step> Steps() const override { return { Wait(600), WaitRead(4000, 3000) }; }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = FrostPetPrints();
                // 2136: 26 fields, fnv 30ec504c
                prints.push_back({ 2136, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 23 }, { "eff0.EffectBonusCoefficient", 1054582243 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 9 }, { "eff0.EffectRealPointsPerLevel", 1058642330 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } });
                return prints;
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*target*/) override
            {
                if (k == 0 && !atRead)
                {
                    PetAction(p, kDefensiveButton);
                }
                else if (k == 1 && !atRead)
                {
                    if (Creature* camel = Get(st.targets[0]))
                    {
                        uint32 const before = p->GetHealth();
                        camel->CastSpell(p, kFireBlast, true);
                        m_hit = p->GetHealth() < before;
                        m_rec.Note("the Camel casts Fire Blast at him by call");
                    }
                }
                else if (k == 1)
                {
                    m_victim = VictimOf(st, p->GetPet());
                    m_swings = uint32(p->getAttackers().size());
                    m_rec.Note("the pet's victim " + m_victim);
                }
            }

            std::string Own(St const& st) const override
            {
                if (st.steps.size() != 2)
                {
                    return "BUG(the steps did not run)";
                }
                std::string const value = "victim=" + m_victim + ",swings=" + U(m_swings);
                if (!m_hit || m_swings)
                {
                    return value + "(INVALID: the Fire Blast did not damage him, or something swung at him)";
                }
                return value + (m_victim == "A" ? "(OK: " : "(BUG: ") +
                       "the Defensive pet takes the unit whose spell damaged him)";
            }

        private:
            static constexpr uint32 kFireBlast = 2136;
            static constexpr uint32 kDefensiveButton = 0x06000001;

            std::string m_victim = "unread";
            uint32 m_swings = 0;
            bool m_hit = false;
        };
    }

    void RegisterPetDefensiveScenarios(Runner& r)
    {
        r.Register(new EnginePetDefensiveDirect());
    }
}
