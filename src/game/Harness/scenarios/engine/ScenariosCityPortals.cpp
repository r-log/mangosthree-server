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

#include "Harness/Harness.h"
#include "Harness/StagedCasterScenario.h"
#include "entities/gameobject/GameObject.h"
#include "entities/player/Player.h"
#include "maps/Map.h"

#include <cmath>
#include <map>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosCityPortals.cpp
 * @brief The objects Portal to Orgrimmar (205273) and Portal to Stormwind (205272) take their user to the city, 3898.
 */

namespace Harness
{
    namespace
    {
        /**
         * S3898 `city-portals`: a player uses the object 205273 and then 205272. Their spells (84506, 84505) are
         * `spell_template` rows, which teleport to the spell's `spell_target_position` row. The harness is on map 1, so
         * Orgrimmar is a near teleport and Stormwind a far one; no client answers either, so each destination is read
         * from the player and the teleport is then called off.
         * `portals`: `orgrimmar=<y at the mage portal's arrival point>,stormwind=<y the same>`. OK at
         * `orgrimmar=y,stormwind=y`; a portal whose spell has no row answers n.
         */
        class CityPortals : public MageProcScenario
        {
        public:
            CityPortals() : MageProcScenario("city-portals", 3898, "portals") {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return std::vector<std::pair<uint32, uint32> >();
            }
            std::vector<Step> Steps() const override { return { Wait(kStepMs), Wait(kStepMs) }; }
            std::vector<SpellPrint> Prints() const override { return std::vector<SpellPrint>(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*target*/) override
            {
                if (atRead || k > 1)
                {
                    return;
                }
                // the arrival points of the mage's Portal Effect: Orgrimmar (17609) and Stormwind (17334)
                uint32 const object = k == 0 ? 205273 : 205272;
                uint32 const map = k == 0 ? 1 : 0;
                float const x = k == 0 ? 1776.5f : -8998.14f;
                float const y = k == 0 ? -4338.8f : 861.254f;

                GameObject* portal = p->SummonGameObject(object, p->Where().X(), p->Where().Y(), p->Where().Z(),
                                                         p->Where().Facing(), kDespawnMs);
                if (!portal)
                {
                    m_rec.Note("object " + U(object) + " was not summoned");
                    return;
                }
                portal->Use(p);

                WorldLocation const& dest = p->GetTeleportDest();
                bool const there = p->IsBeingTeleported() && dest.mapid == map && std::fabs(dest.coord_x - x) < 0.1f &&
                                   std::fabs(dest.coord_y - y) < 0.1f;
                st.seen[k].reads["there"] = there ? 1 : 0;

                if (p->IsBeingTeleportedNear())
                {
                    p->SetSemaphoreTeleportNear(false);
                }
                if (p->IsBeingTeleportedFar())
                {
                    // back on the harness map, where he stood
                    p->SetSemaphoreTeleportFar(false);
                    p->SetMap(GetMap());
                    GetMap()->Add(p);
                }
            }

            std::string Own(St const& st) const override
            {
                if (st.seen.size() != 2 || !st.seen[0].reads.count("there") || !st.seen[1].reads.count("there"))
                {
                    return "BUG(step not run)";
                }
                std::string const value = std::string("orgrimmar=") + (st.seen[0].reads.at("there") ? "y" : "n") +
                                          ",stormwind=" + (st.seen[1].reads.at("there") ? "y" : "n");
                return value + (value == "orgrimmar=y,stormwind=y" ? "(OK: " : "(BUG: ") +
                       "a use of each city portal ends at the mage portal's arrival point)";
            }

        private:
            static constexpr uint32 kStepMs = 1000;
            static constexpr uint32 kDespawnMs = 60000;
        };
    }

    void RegisterCityPortalsScenarios(Runner& r)
    {
        r.Register(new CityPortals());
    }
}
