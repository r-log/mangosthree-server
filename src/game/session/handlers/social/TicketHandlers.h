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

#ifndef MANGOS_H_TICKETHANDLERS
#define MANGOS_H_TICKETHANDLERS

class WorldPacket;
class WorldSession;

/// The client's GM ticket and report opcodes: the ticket status request, a ticket's text updated,
/// the ticket deleted, a ticket created, the ticket system status request, the survey submitted
/// after a ticket is closed, the answer to a resolved ticket, a bug report or suggestion, and a
/// spam complaint, and the help frame's own reports: a bug, a suggestion, a player report and a
/// lag report: static entry points the opcode table binds, each borrowing the session for one
/// call and storing nothing.
struct TicketHandlers
{
    public:
        static void HandleGMTicketGetTicket(WorldSession& session, WorldPacket& recv_data);
        static void HandleGMTicketUpdateText(WorldSession& session, WorldPacket& recv_data);
        static void HandleGMTicketDeleteTicket(WorldSession& session, WorldPacket& recv_data);
        static void HandleGMTicketCreate(WorldSession& session, WorldPacket& recv_data);
        static void HandleGMTicketSystemStatus(WorldSession& session, WorldPacket& recv_data);
        static void HandleGMTicketSurveySubmit(WorldSession& session, WorldPacket& recv_data);
        static void HandleGMResponseResolve(WorldSession& session, WorldPacket& recv_data);
        static void HandleBug(WorldSession& session, WorldPacket& recv_data);
        static void HandleComplain(WorldSession& session, WorldPacket& recv_data);
        static void HandleSupportTicketSubmitBug(WorldSession& session, WorldPacket& recv_data);
        static void HandleSuggestionSubmit(WorldSession& session, WorldPacket& recv_data);
        static void HandleSupportTicketSubmitComplaint(WorldSession& session, WorldPacket& recv_data);
        static void HandleGMLagReport(WorldSession& session, WorldPacket& recv_data);
};

#endif
