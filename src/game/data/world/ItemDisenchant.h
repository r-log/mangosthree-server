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

#ifndef MANGOS_H_ITEMDISENCHANT
#define MANGOS_H_ITEMDISENCHANT

#include "Platform/Define.h"

#include <vector>

struct ItemPrototype;
struct ItemDisenchantLootEntry;

/**
 * The row of ItemDisenchantLoot.dbc an item is disenchanted by, or NULL when it cannot be disenchanted: the
 * client's rule (build 15595). The client refuses a conjured item, one flagged as not for disenchanting, a quest
 * item, one bound to an area or a map, one that stacks, and one with no sell price that no currency buys. The
 * others take the row of their item class, subclass (-1 for any), quality and item level, which holds the
 * Enchanting skill needed.
 *
 * @param proto The item.
 * @param brackets The rows of ItemDisenchantLoot.dbc in file order: a later row wins, one naming the item's
 *                 subclass before one for the whole class.
 * @param soldForCurrency Whether ItemCurrencyCost.db2 lists the item.
 */
ItemDisenchantLootEntry const* DisenchantBracketFor(ItemPrototype const& proto,
                                                    std::vector<ItemDisenchantLootEntry const*> const& brackets,
                                                    bool soldForCurrency);

#endif
