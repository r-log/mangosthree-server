/*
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

#ifndef MANGOS_H_VEHICLEHANDLERS
#define MANGOS_H_VEHICLEHANDLERS

class WorldPacket;
class WorldSession;

/// The client's vehicle opcodes: the controlled vehicle dismissed, an exit asked for, a seat switch
/// asked for, a seat changed on the controlled vehicle or another vehicle boarded through its spell
/// click, the previous and next seat asked for (not handled), a ride on a player's vehicle and a
/// passenger ejected. Static entry points the opcode table binds, each borrowing the session for
/// one call and storing nothing.
struct VehicleHandlers
{
    public:
        static void HandleDismissControlledVehicle(WorldSession& session, WorldPacket& recvPacket);
        static void HandleRequestVehicleExit(WorldSession& session, WorldPacket& recvPacket);
        static void HandleRequestVehicleSwitchSeat(WorldSession& session, WorldPacket& recvPacket);
        static void HandleChangeSeatsOnControlledVehicle(WorldSession& session, WorldPacket& recvPacket);
        static void HandleRequestVehiclePrevSeat(WorldSession& session, WorldPacket& recv_data);
        static void HandleRequestVehicleNextSeat(WorldSession& session, WorldPacket& recv_data);
        static void HandleSetVehicleRecIdAck(WorldSession& session, WorldPacket& recv_data);
        static void HandleRideVehicleInteract(WorldSession& session, WorldPacket& recvPacket);
        static void HandleEjectPassenger(WorldSession& session, WorldPacket& recvPacket);
};

#endif
