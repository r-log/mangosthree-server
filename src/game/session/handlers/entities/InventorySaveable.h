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

/// Whether a handler's transaction may save the player's inventory.

#ifndef MANGOS_H_INVENTORYSAVEABLE
#define MANGOS_H_INVENTORYSAVEABLE

#include "entities/item/Item.h"
#include "entities/player/Player.h"
#include "entities/player/inventory/InventoryMgr.h"

/// Whether every queued item is where it says it is. Player::_SaveInventory writes nothing
/// otherwise, and rows that go with the items must not be written without them.
inline bool IsInventorySaveable(Player& player)
{
    for (Item* item : player.GetItemUpdateQueue())
    {
        if (item && item->GetState() != ITEM_REMOVED &&
            player.GetInventoryMgr().GetItemByPos(item->GetBagSlot(), item->GetSlot()) != item)
        {
            return false;
        }
    }
    return true;
}

#endif
