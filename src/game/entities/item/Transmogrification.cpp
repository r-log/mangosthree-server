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

#include "Transmogrification.h"

#include "data/dbc/DBCStores.h"
#include "data/world/ItemPrototype.h"
#include "spells/data/SpellAuraDefines.h"

namespace
{
    /// The inventory types of one group share their slots; -1 and -2 are the client's own marks.
    int32 const INVENTORY_TYPE_GROUP[MAX_INVTYPE] =
    {
        -2, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, -1, -1, -1, 16, 17, 14, -1, -1, 18, 4, 15, 16, 16, -2, 17, 17, -2, 17
    };

    bool IsBowGunOrCrossbow(ItemPrototype const& proto)
    {
        return proto.Class == ITEM_CLASS_WEAPON &&
               (proto.SubClass == ITEM_SUBCLASS_WEAPON_BOW || proto.SubClass == ITEM_SUBCLASS_WEAPON_GUN ||
                proto.SubClass == ITEM_SUBCLASS_WEAPON_CROSSBOW);
    }

    /// The checks a source and a target share: there is an item, not legendary, a weapon or armour, no fishing pole.
    Transmogrification::Refusal CanBeTransmogrified(ItemPrototype const* proto)
    {
        using Transmogrification::Refusal;

        if (!proto)
        {
            return Refusal::NoItem;
        }
        if (proto->Quality == ITEM_QUALITY_LEGENDARY)
        {
            return Refusal::Legendary;
        }
        if (proto->Class != ITEM_CLASS_ARMOR && proto->Class != ITEM_CLASS_WEAPON)
        {
            return Refusal::InvalidType;
        }
        if (proto->Class == ITEM_CLASS_WEAPON && proto->SubClass == ITEM_SUBCLASS_WEAPON_FISHING_POLE)
        {
            return Refusal::InvalidType;
        }
        return Refusal::None;
    }

    bool EnchantmentGivesStats(uint32 enchantmentId)
    {
        SpellItemEnchantmentEntry const* enchantment = sSpellItemEnchantmentStore.LookupEntry(enchantmentId);
        if (!enchantment)
        {
            return false;
        }

        for (uint32 type : enchantment->Effect)
        {
            if (type == ITEM_ENCHANTMENT_TYPE_DAMAGE || type == ITEM_ENCHANTMENT_TYPE_EQUIP_SPELL ||
                type == ITEM_ENCHANTMENT_TYPE_RESISTANCE || type == ITEM_ENCHANTMENT_TYPE_STAT)
            {
                return true;
            }
        }
        return false;
    }

    bool RandomPropertyGivesStats(int32 randomPropertyId)
    {
        if (randomPropertyId > 0)
        {
            if (ItemRandomPropertiesEntry const* property = sItemRandomPropertiesStore.LookupEntry(randomPropertyId))
            {
                for (uint32 id : property->Enchantment)
                {
                    if (EnchantmentGivesStats(id))
                    {
                        return true;
                    }
                }
            }
        }
        else if (randomPropertyId < 0)
        {
            if (ItemRandomSuffixEntry const* suffix = sItemRandomSuffixStore.LookupEntry(-randomPropertyId))
            {
                for (uint32 id : suffix->Enchantment)
                {
                    if (EnchantmentGivesStats(id))
                    {
                        return true;
                    }
                }
            }
        }
        return false;
    }

    /// Whether an equipped spell of the item applies a proc.
    bool SpellProcs(uint32 spellId)
    {
        SpellEntry const* spell = sSpellStore.LookupEntry(spellId);
        if (!spell)
        {
            return false;
        }

        for (int i = 0; i < MAX_EFFECT_INDEX; ++i)
        {
            SpellEffectEntry const* effect = spell->GetSpellEffect(SpellEffectIndex(i));
            if (effect && effect->Effect == SPELL_EFFECT_APPLY_AURA &&
                (effect->EffectAura == SPELL_AURA_PROC_TRIGGER_SPELL ||
                 effect->EffectAura == SPELL_AURA_PROC_TRIGGER_SPELL_WITH_VALUE))
            {
                return true;
            }
        }
        return false;
    }
}

namespace Transmogrification
{
    bool IsTransmogrifySlot(uint32 slot)
    {
        switch (slot)
        {
            case 0:     // head
            case 2:     // shoulders
            case 14:    // back
            case 4:     // chest
            case 8:     // wrists
            case 9:     // hands
            case 5:     // waist
            case 6:     // legs
            case 7:     // feet
            case 15:    // main hand
            case 16:    // off hand
            case 17:    // ranged
                return true;
            default:
                return false;
        }
    }

    bool ItemHasStats(ItemPrototype const& proto, int32 randomPropertyId)
    {
        for (uint32 i = 0; i < MAX_ITEM_PROTO_STATS; ++i)
        {
            if (proto.ItemStat[i].ItemStatValue > 0)
            {
                return true;
            }
        }

        if (RandomPropertyGivesStats(randomPropertyId) || proto.ScalingStatDistribution > 0)
        {
            return true;
        }

        for (uint32 i = 0; i < MAX_ITEM_PROTO_SPELLS; ++i)
        {
            if (int32(proto.Spells[i].SpellId) <= 0)
            {
                continue;
            }
            if (proto.Spells[i].SpellTrigger == ITEM_SPELLTRIGGER_CHANCE_ON_HIT)
            {
                return true;
            }
            if (proto.Spells[i].SpellTrigger == ITEM_SPELLTRIGGER_ON_EQUIP && SpellProcs(proto.Spells[i].SpellId))
            {
                return true;
            }
        }
        return false;
    }

    Refusal CanBeTarget(Look const& target)
    {
        Refusal const shared = CanBeTransmogrified(target.proto);
        if (shared != Refusal::None)
        {
            return shared;
        }
        if (target.proto->Flags2 & ITEM_FLAG2_CANNOT_BE_TRANSMOGRIFIED)
        {
            return Refusal::InvalidTarget;
        }
        if (!target.soulbound)
        {
            return Refusal::NotSoulbound;
        }
        return target.hasStats ? Refusal::None : Refusal::InvalidTarget;
    }

    Refusal CanBeSource(Look const& source)
    {
        Refusal const shared = CanBeTransmogrified(source.proto);
        if (shared != Refusal::None)
        {
            return shared;
        }
        if (source.proto->Flags2 & ITEM_FLAG2_CANNOT_TRANSMOGRIFY_OTHERS)
        {
            return Refusal::InvalidSource;
        }
        if (source.hasStats || (source.proto->Flags2 & ITEM_FLAG2_SOURCE_WITHOUT_STATS))
        {
            return Refusal::None;
        }
        return Refusal::NoStats;
    }

    Refusal CanTransmogrify(Look const& source, Look const& target)
    {
        Refusal refusal = CanBeTarget(target);
        if (refusal == Refusal::None)
        {
            refusal = CanBeSource(source);
        }
        if (refusal != Refusal::None)
        {
            return refusal;
        }

        ItemPrototype const& from = *source.proto;
        ItemPrototype const& onto = *target.proto;
        if (from.ItemId == onto.ItemId)
        {
            return Refusal::SameItem;
        }
        if (from.Class != onto.Class)
        {
            return Refusal::Mismatch;
        }

        switch (from.InventoryType)
        {
            case INVTYPE_BAG:
            case INVTYPE_TABARD:
            case INVTYPE_RELIC:
            case INVTYPE_BODY:
            case INVTYPE_FINGER:
            case INVTYPE_TRINKET:
            case INVTYPE_AMMO:
            case INVTYPE_QUIVER:
                return Refusal::InvalidType;
            default:
                break;
        }

        if (from.SubClass != onto.SubClass && !(IsBowGunOrCrossbow(from) && IsBowGunOrCrossbow(onto)))
        {
            return Refusal::Mismatch;
        }
        if (from.InventoryType >= MAX_INVTYPE || onto.InventoryType >= MAX_INVTYPE)
        {
            return Refusal::Mismatch;
        }

        int32 const group = INVENTORY_TYPE_GROUP[from.InventoryType];
        bool const oneHandIntoHand = group == -1 && from.InventoryType == INVTYPE_WEAPON &&
            (onto.InventoryType == INVTYPE_WEAPONOFFHAND || onto.InventoryType == INVTYPE_WEAPONMAINHAND);
        if (from.InventoryType == onto.InventoryType || oneHandIntoHand || group == INVENTORY_TYPE_GROUP[onto.InventoryType])
        {
            return Refusal::None;
        }
        return Refusal::Mismatch;
    }

    bool IsSameAppearance(uint32 sourceDisplayId, uint32 ownDisplayId, uint32 shownDisplayId)
    {
        return sourceDisplayId == ownDisplayId || sourceDisplayId == shownDisplayId;
    }
}
