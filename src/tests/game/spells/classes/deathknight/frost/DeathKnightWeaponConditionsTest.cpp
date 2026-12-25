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

/// The weapon conditions of the death knight's passives: whether a spell modifier is listed, asked of the list itself,
/// and the client's weapon subclass masks of Nerves of Cold Steel (one-handed weapons) and Might of the Frozen Wastes
/// (two-handed ones).

#include "support/ItemFixture.h"
#include "support/TestHarness.h"
#include "data/dbc/DBCStores.h"
#include "data/dbc/DBCStructure.h"
#include "data/world/ItemPrototype.h"
#include "entities/player/Player.h"
#include "spells/SpellModMgr.h"

#include <cstring>
#include <memory>

namespace
{
    const uint32 kFirstRow = 94991;             // ids no other test uses
    const uint32 kNervesSubclasses = 41105;     // 49226, 50137, 50138
    const uint32 kMightSubclasses = 354;        // 81330, 81332, 81333

    /// Whether `item` fits a spell that asks for a weapon of the subclasses `mask`.
    bool ItemFits(Item const& item, uint32 row, uint32 mask)
    {
        static SpellEquippedItemsEntry rows[2];
        rows[row].EquippedItemClass = ITEM_CLASS_WEAPON;
        rows[row].EquippedItemSubclass = int32(mask);
        rows[row].EquippedItemInvTypes = 0;
        sSpellEquippedItemsStore.SetEntry(kFirstRow + row, &rows[row]);

        alignas(SpellEntry) static unsigned char bytes[2][sizeof(SpellEntry)];
        std::memset(bytes[row], 0, sizeof(SpellEntry));
        SpellEntry* spell = reinterpret_cast<SpellEntry*>(bytes[row]);
        spell->ID = kFirstRow + row;
        spell->EquippedItemsID = kFirstRow + row;
        return item.IsFitToSpellRequirements(spell);
    }
}

TEST(DeathKnightWeaponConditions_AModifierIsHeldWhileItIsListed)
{
    SpellModMgr mgr;
    float amount = 10.0f;
    ClassFamilyMask const mask(UI64LIT(1));
    Aura const* aura = reinterpret_cast<Aura const*>(&amount);      // an identity, never dereferenced
    SpellModEntry const entry = { aura, false, &amount, SPELLMOD_DAMAGE, SPELLFAMILY_DEATHKNIGHT, &mask, false, 0, 0 };
    SpellModChangedSink const sink = [](SpellModChangedFact const&) {};

    CHECK(!mgr.Holds(aura));
    mgr.Change(entry, true, sink);
    CHECK(mgr.Holds(aura));
    mgr.Change(entry, true, sink);
    CHECK(mgr.Holds(aura));
    mgr.Change(entry, false, sink);     // every listing of the aura goes
    CHECK(!mgr.Holds(aura));
}

TEST(DeathKnightWeaponConditions_TheMasksTellOneHandedFromTwoHanded)
{
    for (uint32 subclass : { ITEM_SUBCLASS_WEAPON_AXE, ITEM_SUBCLASS_WEAPON_MACE, ITEM_SUBCLASS_WEAPON_SWORD })
    {
        CHECK((kNervesSubclasses & (1u << subclass)) != 0);
        CHECK((kMightSubclasses & (1u << subclass)) == 0);
    }
    for (uint32 subclass : { ITEM_SUBCLASS_WEAPON_AXE2, ITEM_SUBCLASS_WEAPON_MACE2, ITEM_SUBCLASS_WEAPON_SWORD2 })
    {
        CHECK((kNervesSubclasses & (1u << subclass)) == 0);
        CHECK((kMightSubclasses & (1u << subclass)) != 0);
    }
}

TEST(DeathKnightWeaponConditions_AOneHandedSwordFitsOnlyTheOneHandedMask)
{
    REQUIRE(ItemFixture::Load().failure.empty());
    std::unique_ptr<Item> const sword = ItemFixture::MakeItem(ItemFixture::kSwordEntry, 1, ObjectGuid());
    REQUIRE(sword != nullptr);

    CHECK(ItemFits(*sword, 0, kNervesSubclasses));
    CHECK(!ItemFits(*sword, 1, kMightSubclasses));
}
