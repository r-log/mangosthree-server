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

/**
 * @file ScenariosEraScripts.cpp
 * @brief The fixes of the 2011 hotfix lists to old dungeon scripts, each on the script the world database binds.
 */

#include "Harness/scenarios/warrior/WarriorScenarioHelpers.h"

#include "ai/CreatureAI.h"
#include "maps/InstanceData.h"
#include "maps/MapManager.h"
#include "maps/MapPersistentStateMgr.h"

#include <string>
#include <vector>


namespace Harness
{
    using namespace WarriorScenarios;

    namespace
    {
        /// A new instance of `mapId` for `p`, with the script data the world database binds to the map; NULL if none
        /// was made. The player is not moved into it.
        Map* NewInstance(Player* p, uint32 mapId)
        {
            Map* map = sMapMgr.CreateMap(mapId, p);
            return map && map->GetInstanceData() ? map : NULL;
        }

        /// The row the instance's creation and its saves left in `instance`.
        void DropInstanceRow(Map* map)
        {
            MapPersistentStateManager::DeleteInstanceFromDB(map->GetInstanceId());
        }

        /**
         * S3560 `engine-brood-afflictions-leave-lair`: a level 85 human warrior holds the five Brood Afflictions
         * (23153, 23154, 23155, 23169, 23170), and Blackwing Lair's instance script is told he leaves its map, as
         * Map::Remove tells it.
         *
         * `lair`: `held=<auras before>,left=<auras after>`. OK at `held=5,left=0`; BUG `held=5,left=5`.
         */
        class EngineBroodAfflictionsLeaveLair : public WarriorProofScenario
        {
        public:
            EngineBroodAfflictionsLeaveLair() : WarriorProofScenario("engine-brood-afflictions-leave-lair", 3560, "lair") {}

        protected:
            bool TakesDamage() const override { return true; }      // the afflictions burn while they are held

            std::vector<Step> Steps() const override { return { Wait(kReadMs) }; }

            std::vector<SpellPrint> Prints() const override { return WarriorPrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                if (!Mark(st, k, atRead) || !p || atRead)
                {
                    return;
                }
                for (uint32 spell : kAfflictions)
                {
                    PutAura(p, spell);
                }
                m_held = Count(*p);
                Map* lair = NewInstance(p, kLair);
                if (lair)
                {
                    lair->GetInstanceData()->OnPlayerLeave(p);
                    m_left = Count(*p);
                    m_readIt = true;
                    DropInstanceRow(lair);
                }
                for (uint32 spell : kAfflictions)
                {
                    p->Auras().RemoveAurasDueToSpell(spell);
                }
            }

            std::string Own(St const& st) const override
            {
                if (!AllStepsRan(st, 1) || !m_readIt)
                {
                    return "BUG(the step did not run or the lair was not made)";
                }
                std::string const value = "held=" + U(m_held) + ",left=" + U(m_left);
                bool const ok = m_held == 5 && m_left == 0;
                return value + (ok ? "(OK: " : "(BUG: ") + "leaving Blackwing Lair ends the Brood Afflictions)";
            }

        private:
            static constexpr uint32 kLair = 469;
            static constexpr uint32 kAfflictions[5] = { 23153, 23154, 23155, 23169, 23170 };
            static constexpr uint32 kReadMs = 500;

            static uint32 Count(Player& p)
            {
                uint32 n = 0;
                for (uint32 spell : kAfflictions)
                {
                    n += p.Auras().HasAura(spell) ? 1 : 0;
                }
                return n;
            }

            uint32 m_held = 0;
            uint32 m_left = 0;
            bool m_readIt = false;
        };

        constexpr uint32 EngineBroodAfflictionsLeaveLair::kAfflictions[5];
    }

    void RegisterEraScriptsScenarios(Runner& r)
    {
        r.Register(new EngineBroodAfflictionsLeaveLair());
    }
}
