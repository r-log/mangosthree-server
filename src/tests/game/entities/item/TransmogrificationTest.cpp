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
#include "data/dbc/DBCStores.h"
#include "data/stores/ServerSpellStore.h"
#include "data/world/ItemPrototype.h"
#include "entities/item/Transmogrification.h"
#include "persistence/characters/inventory/ItemRepository.h"
#include "spells/data/SpellAuraDefines.h"

#include <sstream>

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

    uint32 const kStatEnchant = 990601;
    uint32 const kOtherEnchant = 990602;
    uint32 const kStatProperty = 990611;
    uint32 const kOtherProperty = 990612;
    uint32 const kStatSuffix = 990621;
    uint32 const kProcSpell = 990631;
    uint32 const kProcWithValueSpell = 990632;
    uint32 const kPlainSpell = 990633;

    /// Random properties, a random suffix and their enchantments in the DBC stores, for the scope.
    class SeededRandomStats
    {
        public:
            SeededRandomStats()
            {
                m_stat.ID = kStatEnchant;
                m_stat.Effect[2] = ITEM_ENCHANTMENT_TYPE_STAT;
                m_other.ID = kOtherEnchant;
                m_other.Effect[0] = ITEM_ENCHANTMENT_TYPE_COMBAT_SPELL;
                m_statProperty.ID = kStatProperty;
                m_statProperty.Enchantment[1] = kStatEnchant;
                m_otherProperty.ID = kOtherProperty;
                m_otherProperty.Enchantment[0] = kOtherEnchant;
                m_suffix.ID = kStatSuffix;
                m_suffix.Enchantment[0] = kStatEnchant;
                sSpellItemEnchantmentStore.SetEntry(kStatEnchant, &m_stat);
                sSpellItemEnchantmentStore.SetEntry(kOtherEnchant, &m_other);
                sItemRandomPropertiesStore.SetEntry(kStatProperty, &m_statProperty);
                sItemRandomPropertiesStore.SetEntry(kOtherProperty, &m_otherProperty);
                sItemRandomSuffixStore.SetEntry(kStatSuffix, &m_suffix);
            }

            ~SeededRandomStats()
            {
                sItemRandomSuffixStore.SetEntry(kStatSuffix, NULL);
                sItemRandomPropertiesStore.SetEntry(kOtherProperty, NULL);
                sItemRandomPropertiesStore.SetEntry(kStatProperty, NULL);
                sSpellItemEnchantmentStore.SetEntry(kOtherEnchant, NULL);
                sSpellItemEnchantmentStore.SetEntry(kStatEnchant, NULL);
            }

        private:
            SpellItemEnchantmentEntry m_stat = {};
            SpellItemEnchantmentEntry m_other = {};
            ItemRandomPropertiesEntry m_statProperty = {};
            ItemRandomPropertiesEntry m_otherProperty = {};
            ItemRandomSuffixEntry m_suffix = {};
    };

    /// A spell applying `aura`, in the stores for the rest of the run: an added effect cannot be taken out again.
    void SeedAuraSpell(ServerSpell& spell, uint32 id, AuraType aura)
    {
        spell.Entry().ID = id;
        spell.effect.SpellID = id;
        spell.effect.EffectIndex = EFFECT_INDEX_0;
        spell.effect.Effect = SPELL_EFFECT_APPLY_AURA;
        spell.effect.EffectAura = aura;
        sSpellStore.SetEntry(id, &spell.Entry());
        AddSpellEffectEntry(&spell.effect);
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

TEST(Transmogrification_ARandomPropertyOrSuffixGivesStats)
{
    SeededRandomStats const seeded;
    ItemPrototype const proto = Chest(1);
    CHECK(Transmogrification::ItemHasStats(proto, int32(kStatProperty)));
    CHECK(!Transmogrification::ItemHasStats(proto, int32(kOtherProperty)));
    CHECK(Transmogrification::ItemHasStats(proto, -int32(kStatSuffix)));
    CHECK(!Transmogrification::ItemHasStats(proto, int32(kStatSuffix)));    // no property has that id
    CHECK(!Transmogrification::ItemHasStats(proto, -int32(kStatProperty))); // nor a suffix that one
}

TEST(Transmogrification_AnEquippedSpellThatProcsGivesStats)
{
    static ServerSpell proc;
    static ServerSpell procWithValue;
    static ServerSpell plain;
    SeedAuraSpell(proc, kProcSpell, SPELL_AURA_PROC_TRIGGER_SPELL);                     // 42
    SeedAuraSpell(procWithValue, kProcWithValueSpell, SPELL_AURA_PROC_TRIGGER_SPELL_WITH_VALUE);    // 231
    SeedAuraSpell(plain, kPlainSpell, SPELL_AURA_MOD_STAT);

    ItemPrototype proto = Chest(1);
    proto.Spells[0].SpellTrigger = ITEM_SPELLTRIGGER_ON_EQUIP;
    proto.Spells[0].SpellId = kProcSpell;
    CHECK(Transmogrification::ItemHasStats(proto, 0));
    proto.Spells[0].SpellId = kProcWithValueSpell;
    CHECK(Transmogrification::ItemHasStats(proto, 0));
    proto.Spells[0].SpellId = kPlainSpell;
    CHECK(!Transmogrification::ItemHasStats(proto, 0));
}

TEST(Transmogrification_ThePriceIsTheSellPriceAndAtLeastTheMinimum)
{
    ItemPrototype proto = Chest(1);
    proto.SellPrice = 25000;
    CHECK_EQ(Item::GetSpecialPrice(&proto), 25000u);
    proto.SellPrice = 400;
    CHECK_EQ(Item::GetSpecialPrice(&proto), 10000u);
    proto.SellPrice = 0;
    CHECK_EQ(Item::GetSpecialPrice(&proto), 10000u);
}

TEST(Transmogrification_AnItemThatDoesNotBindStaysBoundOverALoad)
{
    std::unique_ptr<Item> const cloth = ItemFixture::MakeItem(ItemFixture::kClothEntry);
    cloth->SetBinding(true);
    std::ostringstream data;
    for (uint16 i = 0; i < cloth->GetValuesCount(); ++i)
    {
        data << cloth->GetUInt32Value(i) << " ";
    }
    ItemInstanceRow row;
    row.data = data.str();
    Item loaded;
    CHECK(loaded.LoadFromDB(cloth->GetGUIDLow(), row, ObjectGuid()));
    CHECK(loaded.IsSoulBound());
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

TEST(Transmogrification_OthersSeeTheSourcesPrototypeAndDisplay)
{
    ItemFixture::OwnedInventory inventory;
    Item* const sword = ItemFixture::Place(inventory.mgr, INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_MAINHAND,
                                           ItemFixture::MakeItem(ItemFixture::kSwordEntry), ObjectGuid());
    CHECK_EQ(sword->GetVisibleProto()->ItemId, ItemFixture::kSwordEntry);
    CHECK_EQ(inventory.mgr.GetItemDisplayIdInSlot(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_MAINHAND), 20001u);

    uint32 const slot = ITEM_FIELD_ENCHANTMENT_1_1 + TRANSMOGRIFY_ENCHANTMENT_SLOT * MAX_ENCHANTMENT_OFFSET;
    sword->SetUInt32Value(slot, ItemFixture::kHelmEntry);
    CHECK_EQ(sword->GetVisibleProto()->ItemId, ItemFixture::kHelmEntry);
    CHECK_EQ(inventory.mgr.GetItemDisplayIdInSlot(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_MAINHAND), 30001u);

    sword->SetUInt32Value(slot, 12345);                                     // no such item
    CHECK_EQ(sword->GetVisibleProto()->ItemId, ItemFixture::kSwordEntry);
}
