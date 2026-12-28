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

#ifndef MANGOS_H_DEATHHANDLERS
#define MANGOS_H_DEATHHANDLERS

class WorldPacket;
class WorldSession;

/// The client's death and resurrection opcodes: the spirit released, the corpse reclaimed, a
/// resurrection offer answered, the ghost sent to its graveyard, the hearth and resurrect of an
/// area that allows it, and the world map's graveyard list and preference. Static entry points the opcode table binds, each borrowing the session for
/// one call and storing nothing.
struct DeathHandlers
{
    public:
        static void HandleRepopRequest(WorldSession& session, WorldPacket& recv_data);
        static void HandleReclaimCorpse(WorldSession& session, WorldPacket& recv_data);
        static void HandleResurrectResponse(WorldSession& session, WorldPacket& recv_data);
        static void HandleReturnToGraveyard(WorldSession& session, WorldPacket& recv_data);
        static void HandleHearthandResurrect(WorldSession& session, WorldPacket& recv_data);
        static void HandleRequestCemeteryList(WorldSession& session, WorldPacket& recv_data);
        static void HandleSetPreferredCemetery(WorldSession& session, WorldPacket& recv_data);
};

#endif
