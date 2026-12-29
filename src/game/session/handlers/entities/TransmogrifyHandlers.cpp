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

#include "TransmogrifyHandlers.h"

#include "data/world/ItemPrototype.h"
#include "entities/item/Item.h"
#include "entities/item/Transmogrification.h"
#include "entities/player/Player.h"
#include "entities/player/interaction/TradeData.h"
#include "entities/player/inventory/InventoryMgr.h"
#include "Log/Log.h"
#include "session/WorldSession.h"
#include "session/packets/entities/TransmogrifyPackets.h"
#include "WorldPacket.h"

#include <vector>

namespace
{
    /// One checked slot: the worn item and the item whose appearance it takes, none to undo.
    struct Change
    {
        Item* target;
        Item* source;
    };

    Transmogrification::Look LookOf(Item const& item)
    {
        Transmogrification::Look look;
        look.proto = item.GetProto();
        look.hasStats = look.proto && Transmogrification::ItemHasStats(*look.proto, item.GetItemRandomPropertyId());
        look.soulbound = item.IsSoulBound();
        return look;
    }

    /// Whether the player's open trade holds the item, in a slot to be traded or the one that is not.
    bool IsOffered(Player const& player, Item const& item)
    {
        TradeData const* trade = player.GetTradeData();
        return trade && trade->HasItem(item.GetObjectGuid());
    }

    /// The source an entry names, when its appearance may go on `target`; NULL otherwise.
    Item* CheckSource(Player& player, Item const& target, TransmogrifyEntry const& entry)
    {
        Item* source = entry.source ? player.GetInventoryMgr().GetItemByGuid(entry.source) : NULL;
        // not from the bank, and not while it is offered in a trade: the binding would not stop that trade
        if (!source || source->GetEntry() != entry.itemId || InventoryMgr::IsBankPos(source->GetPos()) ||
            IsOffered(player, *source))
        {
            return NULL;
        }

        if (Transmogrification::IsSameAppearance(source->GetProto()->DisplayInfoID, target.GetProto()->DisplayInfoID,
                                                 target.GetVisibleProto()->DisplayInfoID))
        {
            return NULL;
        }

        if (player.CanUseItem(source, false) != EQUIP_ERR_OK)
        {
            return NULL;
        }

        Transmogrification::Refusal const refusal = Transmogrification::CanTransmogrify(LookOf(*source), LookOf(target));
        if (refusal != Transmogrification::Refusal::None)
        {
            DEBUG_LOG("WORLD: transmogrify of %u onto %u refused (%u)", source->GetEntry(), target.GetEntry(), uint32(refusal));
            return NULL;
        }
        return source;
    }
}

void TransmogrifyHandlers::HandleTransmogrifyItems(WorldSession& session, WorldPacket& recv_data)
{
    TransmogrifyRequest request;
    if (!ReadTransmogrifyRequest(recv_data, request, Transmogrification::MAX_ENTRIES))
    {
        recv_data.rpos(recv_data.wpos());
        return;
    }

    Player* player = session.GetPlayer();
    if (!player->GetNPCIfCanInteractWith(request.npc, UNIT_NPC_FLAG_TRANSMOGRIFIER))
    {
        DEBUG_LOG("WORLD: HandleTransmogrifyItems - %s is no transmogrifier in reach", request.npc.GetString().c_str());
        return;
    }

    // The client gets no answer either way: it reads success from the item's fields. So the whole
    // request is checked first, and one bad entry refuses all of it.
    std::vector<Change> changes;
    uint64 cost = 0;
    uint32 slots = 0;
    for (TransmogrifyEntry const& entry : request.entries)
    {
        if (!Transmogrification::IsTransmogrifySlot(entry.slot) || (slots & (1u << entry.slot)))
        {
            return;
        }
        slots |= 1u << entry.slot;

        Item* target = player->GetInventoryMgr().GetItemByPos(INVENTORY_SLOT_BAG_0, uint8(entry.slot));
        if (!target || IsOffered(*player, *target))
        {
            return;
        }

        if (!entry.source && !entry.itemId)
        {
            if (!target->GetEnchantmentId(TRANSMOGRIFY_ENCHANTMENT_SLOT))
            {
                return;
            }
            changes.push_back({ target, NULL });
            continue;
        }

        Item* source = CheckSource(*player, *target, entry);
        if (!source)
        {
            return;
        }
        changes.push_back({ target, source });
        cost += Item::GetSpecialPrice(target->GetProto());
    }

    if (changes.empty() || player->GetMoney() < cost)
    {
        return;
    }

    player->ModifyMoney(-int64(cost));
    for (Change const& change : changes)
    {
        if (change.source)
        {
            change.target->SetEnchantment(TRANSMOGRIFY_ENCHANTMENT_SLOT, change.source->GetEntry(), 0, 0);
            change.target->SetBinding(true);
            change.source->SetBinding(true);
            change.source->EndRefund();                     // its look has been used
            change.source->SetState(ITEM_CHANGED, player);
        }
        else
        {
            change.target->ClearEnchantment(TRANSMOGRIFY_ENCHANTMENT_SLOT);
        }
        change.target->SetState(ITEM_CHANGED, player);
        player->SetVisibleItemSlot(change.target->GetSlot(), change.target);
    }
}
