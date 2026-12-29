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

/// Which row of ItemDisenchantLoot.dbc an item is disenchanted by: the client's rule, over rows of the 15595
/// table, at the edges of its item levels, for each quality, and for the items it refuses.

#include "support/TestHarness.h"
#include "data/world/ItemDisenchant.h"
#include "data/world/ItemPrototype.h"
#include "data/dbc/DBCStructure.h"

#include <vector>

namespace
{
    /// Rows of the client's table (id, class, subclass, quality, item levels, skill), in file order.
    const ItemDisenchantLootEntry kRows[] =
    {
        { 34, ITEM_CLASS_ARMOR,  -1, ITEM_QUALITY_RARE,     51,  55, 175 },
        { 61, ITEM_CLASS_ARMOR,  -1, ITEM_QUALITY_EPIC,     66,  99, 225 },
        { 67, ITEM_CLASS_ARMOR,  -1, ITEM_QUALITY_EPIC,     90, 199, 300 },
        { 96, ITEM_CLASS_ARMOR,  -1, ITEM_QUALITY_UNCOMMON, 290, 305, 425 },
        { 97, ITEM_CLASS_ARMOR,  -1, ITEM_QUALITY_UNCOMMON, 306, 312, 425 },
        { 101, ITEM_CLASS_WEAPON, -1, ITEM_QUALITY_UNCOMMON, 290, 305, 425 },
        { 102, ITEM_CLASS_WEAPON, -1, ITEM_QUALITY_UNCOMMON, 306, 312, 425 },
        { 104, ITEM_CLASS_ARMOR,  -1, ITEM_QUALITY_RARE,    201, 316, 450 },
        { 106, ITEM_CLASS_ARMOR,  -1, ITEM_QUALITY_RARE,    317, 500, 450 },
    };

    std::vector<ItemDisenchantLootEntry const*> Rows()
    {
        std::vector<ItemDisenchantLootEntry const*> rows;
        for (ItemDisenchantLootEntry const& row : kRows)
        {
            rows.push_back(&row);
        }
        return rows;
    }

    ItemPrototype Gear(uint32 itemClass, uint32 quality, uint32 itemLevel)
    {
        ItemPrototype proto = ItemPrototype();
        proto.Class = itemClass;
        proto.Quality = quality;
        proto.ItemLevel = itemLevel;
        proto.Stackable = 1;
        proto.SellPrice = 100;
        return proto;
    }

    /// The id of the item's row, 0 for none.
    uint32 RowOf(ItemPrototype const& proto, bool soldForCurrency = false)
    {
        ItemDisenchantLootEntry const* row = DisenchantBracketFor(proto, Rows(), soldForCurrency);
        return row ? row->ID : 0;
    }
}

TEST(ItemDisenchant_RowByClassQualityAndItemLevel)
{
    CHECK_EQ(RowOf(Gear(ITEM_CLASS_ARMOR, ITEM_QUALITY_UNCOMMON, 305)), 96u);
    CHECK_EQ(RowOf(Gear(ITEM_CLASS_ARMOR, ITEM_QUALITY_UNCOMMON, 306)), 97u);
    CHECK_EQ(RowOf(Gear(ITEM_CLASS_WEAPON, ITEM_QUALITY_UNCOMMON, 305)), 101u);
    CHECK_EQ(RowOf(Gear(ITEM_CLASS_WEAPON, ITEM_QUALITY_UNCOMMON, 306)), 102u);
    CHECK_EQ(RowOf(Gear(ITEM_CLASS_ARMOR, ITEM_QUALITY_RARE, 316)), 104u);
    CHECK_EQ(RowOf(Gear(ITEM_CLASS_ARMOR, ITEM_QUALITY_RARE, 317)), 106u);
    CHECK_EQ(RowOf(Gear(ITEM_CLASS_ARMOR, ITEM_QUALITY_RARE, 55)), 34u);
    CHECK_EQ(RowOf(Gear(ITEM_CLASS_ARMOR, ITEM_QUALITY_EPIC, 89)), 61u);
    // item levels 90 to 99 are in two rows: the later one wins
    CHECK_EQ(RowOf(Gear(ITEM_CLASS_ARMOR, ITEM_QUALITY_EPIC, 90)), 67u);
    // outside every row, another quality, another class
    CHECK_EQ(RowOf(Gear(ITEM_CLASS_ARMOR, ITEM_QUALITY_UNCOMMON, 313)), 0u);
    CHECK_EQ(RowOf(Gear(ITEM_CLASS_WEAPON, ITEM_QUALITY_RARE, 316)), 0u);
    CHECK_EQ(RowOf(Gear(ITEM_CLASS_ARMOR, ITEM_QUALITY_NORMAL, 305)), 0u);
    CHECK_EQ(RowOf(Gear(ITEM_CLASS_ARMOR, ITEM_QUALITY_LEGENDARY, 100)), 0u);
    CHECK_EQ(RowOf(Gear(ITEM_CLASS_CONSUMABLE, ITEM_QUALITY_UNCOMMON, 305)), 0u);
}

TEST(ItemDisenchant_ItemsTheClientRefuses)
{
    const ItemPrototype allowed = Gear(ITEM_CLASS_ARMOR, ITEM_QUALITY_UNCOMMON, 305);
    CHECK_EQ(RowOf(allowed), 96u);

    ItemPrototype proto = allowed;
    proto.Flags = ITEM_FLAG_CONJURED;
    CHECK_EQ(RowOf(proto), 0u);
    proto = allowed;
    proto.Flags = ITEM_FLAG_NO_DISENCHANT;
    CHECK_EQ(RowOf(proto), 0u);
    proto = allowed;
    proto.Bonding = BIND_QUEST_ITEM;
    CHECK_EQ(RowOf(proto), 0u);
    proto = allowed;
    proto.Area = 1;
    CHECK_EQ(RowOf(proto), 0u);
    proto = allowed;
    proto.Map = 1;
    CHECK_EQ(RowOf(proto), 0u);
    proto = allowed;
    proto.Stackable = 20;
    CHECK_EQ(RowOf(proto), 0u);
    proto.Stackable = -1;                                   // no limit
    CHECK_EQ(RowOf(proto), 0u);

    // no sell price: only when a currency buys it
    proto = allowed;
    proto.SellPrice = 0;
    CHECK_EQ(RowOf(proto), 0u);
    CHECK_EQ(RowOf(proto, true), 96u);
}
