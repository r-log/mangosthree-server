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

#include "Harness/Scenario.h"
#include "Harness/Harness.h"
#include "data/dbc/DBCStores.h"
#include "data/hooks/TerrainFacts.h"
#include "data/world/ObjectMgr.h"

#include <string>

// Faults of the world around the players: graveyards, mounts, spawned objects, fishing, pets, active objects and
// summoned objects. Each verdict names what it read.
namespace Harness
{
    namespace
    {
        /// Dying in an area of a nested zone: Booty Bay (The Cape of Stranglethorn, in Stranglethorn Vale) and Kelp'thar
        /// Forest (in Vashj'ir), at the places of the `.tele` of the same name on map 0. Each read is the graveyard found
        /// for an Alliance ghost there, 0 for none: `booty=OK|BUG,kelpthar=OK|BUG`. INVALID when the terrain does not
        /// name a zone that lies inside another one.
        class GraveyardInNestedZone : public Scenario
        {
        public:
            GraveyardInNestedZone() : Scenario("graveyard-in-nested-zone", 4140) {}
            bool UsesPlayer() const override { return true; }

            void Prepare() override
            {
                At(100, [this]()
                {
                    Verdict("booty=" + Read(-14297.2f, 530.99f, 8.78f) + ",kelpthar=" + Read(-4985.18f, 3550.5f, -128.72f));
                });
            }

        private:
            std::string Read(float x, float y, float z)
            {
                uint32 const zone = sTerrainFacts.ZoneId(0, x, y, z);
                AreaTableEntry const* entry = GetAreaEntryByAreaID(zone);
                if (!entry || !entry->ParentAreaID)
                {
                    return "INVALID(zone " + std::to_string(zone) + ")";
                }
                WorldSafeLocsEntry const* grave = sObjectMgr.GetClosestGraveYard(x, y, z, 0, ALLIANCE);
                return (grave ? "OK(" : "BUG(") + std::string("zone ") + std::to_string(zone) + ", graveyard " +
                       std::to_string(grave ? grave->ID : 0) + ")";
            }
        };
    }

    void RegisterWorldFaultsScenarios(Runner& r)
    {
        r.Register(new GraveyardInNestedZone());
    }
}
