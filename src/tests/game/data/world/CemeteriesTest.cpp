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

/// The graveyards of a zone the world map lists, and the one a spirit is sent to by preference.

#include "support/TestHarness.h"
#include "data/world/Cemeteries.h"
#include "data/world/ObjectMgr.h"

#include <vector>

// Links of a zone no other test uses: one of each team, one of both, and one of another zone.
TEST(Cemeteries_AZoneListsTheGraveyardsThatServeTheTeam)
{
    sObjectMgr.AddGraveYardLink(32, 990001, ALLIANCE, false);
    sObjectMgr.AddGraveYardLink(649, 990001, HORDE, false);
    sObjectMgr.AddGraveYardLink(850, 990001, TEAM_BOTH_ALLOWED, false);
    sObjectMgr.AddGraveYardLink(1700, 990002, ALLIANCE, false);

    std::vector<uint32> const alliance = Cemeteries::OfZone(990001, ALLIANCE, 2000);
    REQUIRE(alliance.size() == 2);
    CHECK_EQ(alliance[0], 32u);
    CHECK_EQ(alliance[1], 850u);

    CHECK(Cemeteries::Serves(649, 990001, HORDE));
    CHECK(!Cemeteries::Serves(649, 990001, ALLIANCE));
    CHECK(!Cemeteries::Serves(1700, 990001, ALLIANCE));
    CHECK(Cemeteries::OfZone(990003, ALLIANCE, 2000).empty());
}
