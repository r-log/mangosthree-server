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

/// @file ArchaeologyHandlers.cpp
/// @brief The client asks for its Archaeology history.

#include "ArchaeologyHandlers.h"
#include "entities/player/archaeology/PlayerArchaeology.h"
#include "entities/player/Player.h"
#include "session/packets/entities/ArchaeologyPackets.h"
#include "session/WorldSession.h"
#include "WorldPacket.h"

#include <vector>

void ArchaeologyHandlers::HandleRequestResearchHistory(WorldSession& session, WorldPacket& /*recv_data*/)
{
    // every request is answered: the client keeps asking until it has an answer
    std::vector<ResearchCompleteFact> solved;
    for (auto const& [project, history] : PlayerArchaeology::MgrOf(*session.GetPlayer()).Solved())
    {
        solved.push_back({ project, history.count, history.firstTime });
    }
    WorldPacket data;
    BuildResearchHistoryPacket(data, solved);
    session.SendPacket(&data);
}
