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

/// The disconnect of a character whose save failed.

#include "SaveFailure.h"
#include "entities/creature/Pet.h"
#include "entities/player/Player.h"
#include "entities/player/PlayerRegistry.h"
#include "persistence/characters/CharacterTransaction.h"
#include "Log/Log.h"
#include <functional>

void SaveFailure::DisconnectFailed()
{
    // What a failed transaction changed outside its characters is taken back first.
    for (std::function<void()> const& undo : CharacterTransaction::TakeFailureUndos())
    {
        undo();
    }

    for (uint32 guidLow : CharacterTransaction::TakeFailed())
    {
        ObjectGuid const guid(HIGHGUID_PLAYER, guidLow);
        // Offline, or gone already: his next login reads the database as it is.
        if (!sPlayerRegistry.Find(guid, false))
        {
            continue;
        }
        sLog.outError("A database transaction of %s failed: disconnected without a save", guid.GetString().c_str());

        // The logout saves no player, but it puts the pet away and may save a ghost: dropped too,
        // and by this nothing of the logout can fail and bring him here again.
        CharacterTransaction::Dropping const drop(guidLow);
        sPlayerRegistry.Kick(guid);
    }
}
