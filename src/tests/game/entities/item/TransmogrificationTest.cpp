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

/// The rules of transmogrification as the 4.3.4 client applies them: the slots that take an appearance,
/// which items carry stats, every reason the client has for refusing a source or a target, and what an
/// item with a transmogrification shows and binds by.

#include "support/TestHarness.h"
#include "support/ItemFixture.h"
#include "data/world/ItemPrototype.h"
#include "entities/item/Transmogrification.h"

#include <memory>

using Transmogrification::Look;
using Transmogrification::Refusal;

namespace
{
    ItemPrototype Proto(uint32 entry, uint32 itemClass, uint32 subClass, uint32 inventoryType)
    {
        ItemPrototype proto = {};
        proto.ItemId = entry;
        proto.Class = itemClass;
        proto.SubClass = subClass;
        proto.InventoryType = inventoryType;
        proto.Quality = ITEM_QUALITY_RARE;
        return proto;
    }

    ItemPrototype Chest(uint32 entry, uint32 subClass = ITEM_SUBCLASS_ARMOR_MAIL)
    {
        return Proto(entry, ITEM_CLASS_ARMOR, subClass, INVTYPE_CHEST);
    }

    Look With(ItemPrototype const& proto, bool hasStats = true, bool soulbound = true)
    {
        Look look;
        look.proto = &proto;
        look.hasStats = hasStats;
        look.soulbound = soulbound;
        return look;
    }

    uint32 Code(Refusal refusal)
    {
        return uint32(refusal);
    }

    uint32 Weapons(uint32 fromSub, uint32 fromType, uint32 ontoSub, uint32 ontoType)
    {
        ItemPrototype const from = Proto(1, ITEM_CLASS_WEAPON, fromSub, fromType);
        ItemPrototype const onto = Proto(2, ITEM_CLASS_WEAPON, ontoSub, ontoType);
        return Code(Transmogrification::CanTransmogrify(With(from), With(onto)));
    }
}

TEST(Transmogrification_OnlyTheAppearanceSlotsAreTaken)
{
    uint32 taken = 0;
    for (uint32 slot = 0; slot < 32; ++slot)
    {
        taken |= Transmogrification::IsTransmogrifySlot(slot) ? 1u << slot : 0u;
    }
    CHECK_EQ(taken, uint32((1u << 0) | (1u << 2) | (1u << 4) | (1u << 5) | (1u << 6) | (1u << 7) | (1u << 8) |
                           (1u << 9) | (1u << 14) | (1u << 15) | (1u << 16) | (1u << 17)));
}

TEST(Transmogrification_EveryRefusalHasItsReason)
{
    ItemPrototype const target = Chest(1);
    ItemPrototype const source = Chest(2);
    CHECK_EQ(Code(Transmogrification::CanTransmogrify(With(source), With(target))), 0u);

    CHECK_EQ(Code(Transmogrification::CanTransmogrify(With(source), Look())), 1u);           // no item
    CHECK_EQ(Code(Transmogrification::CanTransmogrify(Look(), With(target))), 1u);
    CHECK_EQ(Code(Transmogrification::CanTransmogrify(With(source), With(target, true, false))), 2u);
    CHECK_EQ(Code(Transmogrification::CanTransmogrify(With(source, true, false), With(target))), 0u);

    ItemPrototype legendary = Chest(3);
    legendary.Quality = ITEM_QUALITY_LEGENDARY;
    CHECK_EQ(Code(Transmogrification::CanTransmogrify(With(legendary), With(target))), 3u);
    CHECK_EQ(Code(Transmogrification::CanTransmogrify(With(source), With(legendary))), 3u);

    ItemPrototype const ring = Proto(4, ITEM_CLASS_ARMOR, 0, INVTYPE_FINGER);
    ItemPrototype const otherRing = Proto(5, ITEM_CLASS_ARMOR, 0, INVTYPE_FINGER);
    CHECK_EQ(Code(Transmogrification::CanTransmogrify(With(ring), With(otherRing))), 4u);
    ItemPrototype const gem = Proto(6, 3, 0, INVTYPE_CHEST);
    CHECK_EQ(Code(Transmogrification::CanTransmogrify(With(gem), With(target))), 4u);
    CHECK_EQ(Weapons(ITEM_SUBCLASS_WEAPON_FISHING_POLE, INVTYPE_2HWEAPON,
                     ITEM_SUBCLASS_WEAPON_FISHING_POLE, INVTYPE_2HWEAPON), 4u);

    ItemPrototype barred = Chest(7);
    barred.Flags2 = ITEM_FLAG2_CANNOT_BE_TRANSMOGRIFIED;
    CHECK_EQ(Code(Transmogrification::CanTransmogrify(With(source), With(barred))), 5u);
    CHECK_EQ(Code(Transmogrification::CanTransmogrify(With(source), With(target, false))), 5u);

    CHECK_EQ(Code(Transmogrification::CanTransmogrify(With(Chest(8, ITEM_SUBCLASS_ARMOR_CLOTH)), With(target))), 6u);
    CHECK_EQ(Code(Transmogrification::CanTransmogrify(With(source), With(Chest(1)))), 0u);
    ItemPrototype const legs = Proto(9, ITEM_CLASS_ARMOR, ITEM_SUBCLASS_ARMOR_MAIL, INVTYPE_LEGS);
    CHECK_EQ(Code(Transmogrification::CanTransmogrify(With(legs), With(target))), 6u);
    CHECK_EQ(Code(Transmogrification::CanTransmogrify(With(Proto(10, ITEM_CLASS_WEAPON, 0, INVTYPE_WEAPON)),
                                                      With(target))), 6u);

    ItemPrototype const same = Chest(1);
    CHECK_EQ(Code(Transmogrification::CanTransmogrify(With(same), With(target))), 7u);

    ItemPrototype noSource = Chest(11);
    noSource.Flags2 = ITEM_FLAG2_CANNOT_TRANSMOGRIFY_OTHERS;
    CHECK_EQ(Code(Transmogrification::CanTransmogrify(With(noSource), With(target))), 8u);

    CHECK_EQ(Code(Transmogrification::CanTransmogrify(With(source, false), With(target))), 9u);
    ItemPrototype bare = Chest(12);
    bare.Flags2 = ITEM_FLAG2_SOURCE_WITHOUT_STATS;
    CHECK_EQ(Code(Transmogrification::CanTransmogrify(With(bare, false), With(target))), 0u);
}

TEST(Transmogrification_InventoryTypesAndSubclassesThatGoTogether)
{
    // a robe goes on a chest
    ItemPrototype robe = Chest(1);
    robe.InventoryType = INVTYPE_ROBE;
    ItemPrototype const chest = Chest(2);
    CHECK_EQ(Code(Transmogrification::CanTransmogrify(With(robe), With(chest))), 0u);

    uint32 const sword = 7;
    CHECK_EQ(Weapons(sword, INVTYPE_WEAPON, sword, INVTYPE_WEAPONMAINHAND), 0u);
    CHECK_EQ(Weapons(sword, INVTYPE_WEAPON, sword, INVTYPE_WEAPONOFFHAND), 0u);
    CHECK_EQ(Weapons(sword, INVTYPE_WEAPONMAINHAND, sword, INVTYPE_WEAPON), 6u);
    CHECK_EQ(Weapons(sword, INVTYPE_WEAPONOFFHAND, sword, INVTYPE_WEAPONMAINHAND), 6u);
    CHECK_EQ(Weapons(ITEM_SUBCLASS_WEAPON_BOW, INVTYPE_RANGED, ITEM_SUBCLASS_WEAPON_GUN, INVTYPE_RANGEDRIGHT), 0u);
    CHECK_EQ(Weapons(ITEM_SUBCLASS_WEAPON_CROSSBOW, INVTYPE_RANGEDRIGHT, ITEM_SUBCLASS_WEAPON_BOW, INVTYPE_RANGED), 0u);
    CHECK_EQ(Weapons(19, INVTYPE_RANGEDRIGHT, ITEM_SUBCLASS_WEAPON_BOW, INVTYPE_RANGED), 6u);   // a wand
}

TEST(Transmogrification_AnItemsStatsAreItsStatsScalingOrProcs)
{
    ItemPrototype proto = Chest(1);
    CHECK(!Transmogrification::ItemHasStats(proto, 0));

    proto.ItemStat[9].ItemStatValue = 5;
    CHECK(Transmogrification::ItemHasStats(proto, 0));
    proto.ItemStat[9].ItemStatValue = 0;

    proto.ScalingStatDistribution = 1;
    CHECK(Transmogrification::ItemHasStats(proto, 0));
    proto.ScalingStatDistribution = 0;

    proto.Spells[4].SpellId = 12345;
    proto.Spells[4].SpellTrigger = ITEM_SPELLTRIGGER_ON_USE;
    CHECK(!Transmogrification::ItemHasStats(proto, 0));
    proto.Spells[4].SpellTrigger = ITEM_SPELLTRIGGER_CHANCE_ON_HIT;
    CHECK(Transmogrification::ItemHasStats(proto, 0));
}

TEST(Transmogrification_TheSameLookAsOwnOrShownIsSameAppearance)
{
    CHECK(Transmogrification::IsSameAppearance(10, 10, 20));
    CHECK(Transmogrification::IsSameAppearance(20, 10, 20));
    CHECK(!Transmogrification::IsSameAppearance(30, 10, 20));
}

TEST(Transmogrification_TheSlotShowsTheSourceAndBindsByNoEnchant)
{
    std::unique_ptr<Item> const sword = ItemFixture::MakeItem(ItemFixture::kSwordEntry);
    CHECK_EQ(sword->GetVisibleEntry(), ItemFixture::kSwordEntry);

    sword->SetUInt32Value(ITEM_FIELD_ENCHANTMENT_1_1 + TRANSMOGRIFY_ENCHANTMENT_SLOT * MAX_ENCHANTMENT_OFFSET, 12345);
    CHECK_EQ(sword->GetVisibleEntry(), 12345u);
    CHECK_EQ(sword->GetEntry(), ItemFixture::kSwordEntry);
    CHECK(!sword->IsBoundByEnchant());
}
