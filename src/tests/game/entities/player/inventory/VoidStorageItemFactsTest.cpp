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

/// What a real item says of a void storage deposit: each fact read from the field or the template
/// column it comes from.

#include "support/TestHarness.h"
#include "support/ItemFixture.h"
#include "data/dbc/DBCStores.h"
#include "data/world/ItemPrototype.h"
#include "entities/player/inventory/VoidStorageItemFacts.h"

#include <memory>

using VoidStorageRules::DepositFacts;
using VoidStorageRules::ItemFacts;

namespace
{
    /// The facts of the item with its template as `change` leaves a copy of it.
    template <class Change>
    DepositFacts With(Item& item, Change change, ItemLimitCategoryEntry const* category = NULL)
    {
        ItemPrototype proto = *item.GetProto();
        change(proto);
        return ItemFacts(item, proto, category);
    }

    void Unchanged(ItemPrototype&) {}
}

TEST(VoidStorageItemFacts_FromTheItemsFields)
{
    REQUIRE(ItemFixture::Load().loaded);
    std::unique_ptr<Item> item = ItemFixture::MakeItem(ItemFixture::kSwordEntry);
    REQUIRE(item != NULL);

    DepositFacts facts = With(*item, Unchanged);
    CHECK(!facts.hasLoot && !facts.wrapped && !facts.stackable && !facts.bound && !facts.letter);
    CHECK(!facts.filledBag && !facts.damaged && !facts.usedCharges && !facts.timed);

    item->SetBinding(true);
    CHECK(With(*item, Unchanged).bound);
    item->SetFlag(ITEM_FIELD_FLAGS, ITEM_DYNFLAG_WRAPPED);
    CHECK(With(*item, Unchanged).wrapped);
    CHECK(!With(*item, Unchanged).letter);
    item->SetFlag(ITEM_FIELD_FLAGS, ITEM_DYNFLAG_READABLE);
    CHECK(With(*item, Unchanged).letter);
    item->SetUInt32Value(ITEM_FIELD_DURABILITY, item->GetUInt32Value(ITEM_FIELD_MAXDURABILITY) - 1);
    CHECK(With(*item, Unchanged).damaged);
    item->SetUInt32Value(ITEM_FIELD_DURATION, 60);
    CHECK(With(*item, Unchanged).timed);
}

TEST(VoidStorageItemFacts_FromTheTemplate)
{
    REQUIRE(ItemFixture::Load().loaded);
    std::unique_ptr<Item> item = ItemFixture::MakeItem(ItemFixture::kSwordEntry);
    REQUIRE(item != NULL);

    DepositFacts const none = With(*item, [](ItemPrototype& p)
    {
        p.Bonding = 0, p.ItemLimitCategory = 0, p.MaxCount = 0, p.Flags = 0, p.HolidayId = 0, p.Stackable = 1;
    });
    CHECK(!none.questBound && !none.limitedCategory && !none.unique && !none.lootable && !none.conjured);
    CHECK(!none.holiday && !none.stackable);

    CHECK(With(*item, [](ItemPrototype& p) { p.Stackable = 5; }).stackable);
    CHECK(With(*item, [](ItemPrototype& p) { p.Bonding = BIND_QUEST_ITEM; }).questBound);
    CHECK(With(*item, [](ItemPrototype& p) { p.MaxCount = 1; }).unique);
    CHECK(With(*item, [](ItemPrototype& p) { p.Flags = ITEM_FLAG_LOOTABLE; }).lootable);
    CHECK(!With(*item, [](ItemPrototype& p) { p.Flags = ITEM_FLAG_LOOTABLE; }).conjured);
    CHECK(With(*item, [](ItemPrototype& p) { p.Flags = ITEM_FLAG_CONJURED; }).conjured);
    CHECK(With(*item, [](ItemPrototype& p) { p.HolidayId = 141; }).holiday);

    // A limit category bounds what is held unless its row says it bounds what is worn.
    auto limited = [](ItemPrototype& p) { p.ItemLimitCategory = 2; };
    ItemLimitCategoryEntry held = {};
    ItemLimitCategoryEntry equipped = {};
    equipped.Flags = ITEM_LIMIT_CATEGORY_MODE_EQUIP;
    CHECK(With(*item, limited, &held).limitedCategory);
    CHECK(!With(*item, limited, &equipped).limitedCategory);
    CHECK(With(*item, limited).limitedCategory);
}

TEST(VoidStorageItemFacts_AFilledBag)
{
    REQUIRE(ItemFixture::Load().loaded);
    std::unique_ptr<Bag> bag = ItemFixture::MakeBag(ItemFixture::kBagEntry);
    std::unique_ptr<Item> content = ItemFixture::MakeItem(ItemFixture::kSwordEntry);
    REQUIRE(bag && content);

    CHECK(!With(*bag, Unchanged).filledBag);
    bag->StoreItem(0, content.release(), false);
    CHECK(With(*bag, Unchanged).filledBag);
}

TEST(VoidStorageItemFacts_UsedChargesAndABindingEnchant)
{
    REQUIRE(ItemFixture::Load().loaded);
    std::unique_ptr<Item> item = ItemFixture::MakeItem(ItemFixture::kSwordEntry);
    REQUIRE(item != NULL);

    // HasMaxCharges reads the loaded template, so the charges are set there, and put back.
    ItemPrototype& proto = const_cast<ItemPrototype&>(*item->GetProto());
    int32 const charges = proto.Spells[0].SpellCharges;
    proto.Spells[0].SpellCharges = 3;
    item->SetSpellCharges(0, 3);
    CHECK(!With(*item, Unchanged).usedCharges);
    item->SetSpellCharges(0, 2);
    CHECK(With(*item, Unchanged).usedCharges);
    proto.Spells[0].SpellCharges = charges;

    uint32 const kBinding = 990701;
    SpellItemEnchantmentEntry enchant = {};
    enchant.ID = kBinding;
    enchant.Flags = ENCHANTMENT_CAN_SOULBOUND;
    sSpellItemEnchantmentStore.SetEntry(kBinding, &enchant);
    // written to the field: Item::SetEnchantment would also tell the owner, and there is none
    item->SetUInt32Value(ITEM_FIELD_ENCHANTMENT_1_1 + PERM_ENCHANTMENT_SLOT * MAX_ENCHANTMENT_OFFSET + ENCHANTMENT_ID_OFFSET,
                         kBinding);
    CHECK(!item->IsSoulBound());
    CHECK(With(*item, Unchanged).bound);
    sSpellItemEnchantmentStore.SetEntry(kBinding, NULL);
}
