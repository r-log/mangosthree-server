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

/**
 * @file VoidStorageItemFacts.cpp
 * @brief An item's facts for a void storage deposit.
 */

#include "VoidStorageItemFacts.h"

#include "entities/item/Bag.h"
#include "entities/item/Item.h"
#include "data/dbc/DBCStructure.h"
#include "data/world/ItemPrototype.h"

namespace VoidStorageRules
{
    DepositFacts ItemFacts(Item& item, ItemPrototype const& proto, ItemLimitCategoryEntry const* limitCategory)
    {
        DepositFacts facts;
        facts.hasLoot = item.HasGeneratedLoot();
        facts.wrapped = item.HasFlag(ITEM_FIELD_FLAGS, ITEM_DYNFLAG_WRAPPED);
        facts.stackable = proto.Stackable != 1;
        facts.bound = item.IsSoulBound() || item.IsBoundByEnchant();
        facts.letter = item.HasFlag(ITEM_FIELD_FLAGS, ITEM_DYNFLAG_READABLE);
        facts.filledBag = item.IsBag() && !static_cast<Bag&>(item).IsEmpty();
        facts.damaged = item.GetUInt32Value(ITEM_FIELD_DURABILITY) != item.GetUInt32Value(ITEM_FIELD_MAXDURABILITY);
        facts.usedCharges = !item.HasMaxCharges();
        facts.questBound = proto.Bonding == BIND_QUEST_ITEM;
        // A category with no row is taken to bound how many are held.
        facts.limitedCategory = proto.ItemLimitCategory &&
                                (!limitCategory || !(limitCategory->Flags & ITEM_LIMIT_CATEGORY_MODE_EQUIP));
        facts.unique = proto.MaxCount >= 1;
        facts.lootable = proto.Flags & ITEM_FLAG_LOOTABLE;
        facts.conjured = proto.Flags & ITEM_FLAG_CONJURED;
        facts.holiday = proto.HolidayId != 0;
        facts.timed = item.GetUInt32Value(ITEM_FIELD_DURATION) > 0;
        return facts;
    }
}
