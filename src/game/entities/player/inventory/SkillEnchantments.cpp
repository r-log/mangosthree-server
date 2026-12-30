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

#include "SkillEnchantments.h"

#include "InventoryMgr.h"
#include "data/dbc/DBCStores.h"
#include "entities/item/Item.h"
#include "entities/player/Player.h"
#include "spells/data/SpellMgr.h"

#include <utility>

namespace
{
    /// The enchantment that added the socket the gem in `slot` sits in; NULL for a socket of the item's own.
    SpellItemEnchantmentEntry const* AddedSocketEnchantment(Item const& item, uint8 slot)
    {
        if (slot < SOCK_ENCHANTMENT_SLOT || slot >= SOCK_ENCHANTMENT_SLOT + MAX_GEM_SOCKETS ||
            item.GetProto()->Socket[slot - SOCK_ENCHANTMENT_SLOT].Color)
        {
            return NULL;
        }
        return sSpellItemEnchantmentStore.LookupEntry(item.GetEnchantmentId(PRISMATIC_ENCHANTMENT_SLOT));
    }

    bool AsksForProfession(SpellItemEnchantmentEntry const* enchant)
    {
        return enchant && IsProfessionSkill(enchant->RequiredSkillID);
    }
}

bool SkillEnchantments::Meets(Player const& player, Item const& item, uint8 slot,
                              SpellItemEnchantmentEntry const& enchant)
{
    auto const met = [&player](SpellItemEnchantmentEntry const* asking)
    {
        return !AsksForProfession(asking) || player.GetSkillValue(asking->RequiredSkillID) >= asking->RequiredSkillRank;
    };
    return met(&enchant) && met(AddedSocketEnchantment(item, slot));
}

bool SkillEnchantments::Admit(Player const& player, Item const& item, uint8 slot,
                              SpellItemEnchantmentEntry const& enchant, bool apply)
{
    if (!AsksForProfession(&enchant) && !AsksForProfession(AddedSocketEnchantment(item, slot)))
    {
        return true;
    }

    std::pair<uint32, uint8> const key(item.GetGUIDLow(), slot);
    if (!apply)
    {
        return m_inEffect.erase(key) != 0;
    }
    // a broken item gives nothing, so nothing of it is in effect
    return !item.IsBroken() && Meets(player, item, slot, enchant) && m_inEffect.insert(key).second;
}

void SkillEnchantments::Refresh(Player& player, uint32 skill)
{
    if (!m_held && IsProfessionSkill(skill))
    {
        Follow(player, skill);
    }
}

void SkillEnchantments::Release(Player& player)
{
    m_held = false;
    Follow(player, 0);
}

void SkillEnchantments::Follow(Player& player, uint32 skill)
{
    for (uint8 i = EQUIPMENT_SLOT_START; i < EQUIPMENT_SLOT_END; ++i)
    {
        Item* item = player.GetInventoryMgr().GetItemByPos(INVENTORY_SLOT_BAG_0, i);
        if (!item || item->IsBroken())
        {
            continue;
        }

        for (uint8 s = PERM_ENCHANTMENT_SLOT; s <= PRISMATIC_ENCHANTMENT_SLOT; ++s)
        {
            EnchantmentSlot const slot = EnchantmentSlot(s);
            SpellItemEnchantmentEntry const* enchant = sSpellItemEnchantmentStore.LookupEntry(item->GetEnchantmentId(slot));
            if (!enchant)
            {
                continue;
            }

            SpellItemEnchantmentEntry const* socket = AddedSocketEnchantment(*item, slot);
            if (!AsksForProfession(enchant) && !AsksForProfession(socket))
            {
                continue;
            }
            if (skill && enchant->RequiredSkillID != skill && (!socket || socket->RequiredSkillID != skill))
            {
                continue;
            }

            bool const met = Meets(player, *item, slot, *enchant);
            if (met != (m_inEffect.count(std::make_pair(item->GetGUIDLow(), s)) != 0))
            {
                player.ApplyEnchantment(item, slot, met);
            }
        }
    }
}
