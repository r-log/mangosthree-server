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
 * @file ItemRefundHandlers.cpp
 * @brief The item refund requests: the price paid, and the return.
 */

#include "ItemRefundHandlers.h"

#include "data/dbc/DB2Stores.h"
#include "data/dbc/DBCStores.h"
#include "data/world/ObjectMgr.h"
#include "entities/item/Item.h"
#include "entities/player/Player.h"
#include "entities/player/interaction/TradeData.h"
#include "entities/player/inventory/CurrencyMgr.h"
#include "entities/player/inventory/InventoryMgr.h"
#include "persistence/characters/CharacterTransaction.h"
#include "persistence/characters/inventory/ItemRefundRepository.h"
#include "session/WorldSession.h"
#include "session/handlers/entities/InventorySaveable.h"
#include "session/packets/entities/ItemRefundPackets.h"
#include "social/mail/Mail.h"
#include "Log/Log.h"
#include "Opcodes.h"
#include "WorldPacket.h"

#include <algorithm>
#include <map>
#include <memory>
#include <vector>

namespace
{
    using namespace ItemRefundRules;

    /// The price of the item's right, if the item is this player's purchase and still within the
    /// limit; a right past it is ended.
    bool PriceOf(Player& player, Item& item, Cost& cost)
    {
        ItemRefund const* refund = item.GetRefund();
        if (!refund || refund->buyer != player.GetGUIDLow() || item.GetOwnerGuid() != player.GetObjectGuid())
        {
            return false;
        }
        if (Expired(refund->playedTime, player.GetTotalPlayedTime()))
        {
            item.EndRefund();
            return false;
        }
        ItemExtendedCostEntry const* entry = sItemExtendedCostStore.LookupEntry(refund->extendedCost);
        if (!entry)
        {
            return false;
        }
        cost = CostOf(*entry, refund->money);
        return true;
    }

    /// The cost as the client shows it: whole currency units.
    Cost Shown(Cost cost)
    {
        for (Part& part : cost.currencies)
        {
            if (CurrencyTypesEntry const* currency = part.id ? sCurrencyTypesStore.LookupEntry(part.id) : NULL)
            {
                part.count = uint32(part.count / currency->GetPrecision());
            }
        }
        return cost;
    }

    void SendResult(WorldSession& session, ObjectGuid item, Result result, Cost const* cost)
    {
        WorldPacket data;
        ItemRefundPackets::BuildResult(data, item, result, cost);
        session.SendPacket(&data);
    }

    /// Whether the item may leave the inventory now.
    bool MayLeave(Player& player, Item& item)
    {
        if (!player.IsAlive() || item.IsInTrade() || item.IsNotEmptyBag() ||
            (player.GetTradeData() && player.GetTradeData()->HasItem(item.GetObjectGuid())) ||
            player.GetLootGuid() == item.GetObjectGuid() || item.HasFlag(ITEM_FIELD_FLAGS, ITEM_DYNFLAG_WRAPPED))
        {
            return false;
        }
        // A bank item is out of reach: the client offers the return at a merchant, from the bags and the body.
        if (InventoryMgr::IsInventoryPos(item.GetBagSlot(), item.GetSlot()))
        {
            return true;
        }
        return InventoryMgr::IsEquipmentPos(item.GetBagSlot(), item.GetSlot()) &&
               player.CanUnequipItem(item.GetPos(), false) == EQUIP_ERR_OK;
    }

    /// Makes the items of the cost, in stacks no larger than the item allows, in no bag yet.
    bool MakeItems(Player& player, Cost const& cost, std::vector<std::unique_ptr<Item>>& made)
    {
        for (Part const& part : cost.items)
        {
            if (!part.id)
            {
                continue;
            }
            ItemPrototype const* proto = ObjectMgr::GetItemPrototype(part.id);
            if (!proto)
            {
                return false;
            }
            for (uint32 left = part.count; left;)
            {
                uint32 const count = std::min(left, proto->GetMaxStackSize());
                std::unique_ptr<Item> item(Item::CreateItem(part.id, count));
                if (!item)
                {
                    return false;
                }
                // What was paid may have been bound: what comes back is, if it binds at all.
                if (proto->Bonding != NO_BIND)
                {
                    item->SetBinding(true);
                }
                // Last: with an owner, a change queues the item for the save.
                item->SetOwnerGuid(player.GetObjectGuid());
                made.push_back(std::move(item));
                left -= count;
            }
        }
        return true;
    }

    /// Whether the returned items fit the bags once `leaving` is gone, and may be held.
    Result RoomFor(Player& player, Item& leaving, std::vector<std::unique_ptr<Item>> const& made)
    {
        if (made.empty())
        {
            return RESULT_OK;
        }

        std::map<uint32, uint32> perEntry;
        std::vector<Item*> items;
        for (std::unique_ptr<Item> const& item : made)
        {
            items.push_back(item.get());
            perEntry[item->GetEntry()] += item->GetCount();
        }
        for (auto const& [entry, count] : perEntry)
        {
            if (player.CanTakeMoreSimilarItems(entry, count) != EQUIP_ERR_OK)
            {
                return RESULT_UNABLE;
            }
        }

        // The room test counts an item in a trade as gone.
        leaving.SetInTrade(true);
        InventoryResult const fits = player.CanStoreItems(items.data(), int(items.size()));
        leaving.SetInTrade(false);
        return fits == EQUIP_ERR_OK ? RESULT_OK : RESULT_BAGS_FULL;
    }

    /// Whether the money and every currency of the cost fit on the character.
    Result CapsAllow(Player& player, Cost const& cost)
    {
        if (cost.money && player.GetMoney() + cost.money > MAX_MONEY_AMOUNT)
        {
            return RESULT_UNABLE;
        }

        std::map<uint32, uint32> perCurrency;
        for (Part const& part : cost.currencies)
        {
            if (part.id)
            {
                perCurrency[part.id] += part.count;
            }
        }
        for (auto const& [id, count] : perCurrency)
        {
            CurrencyTypesEntry const* currency = sCurrencyTypesStore.LookupEntry(id);
            if (!currency)
            {
                continue;
            }
            uint32 const cap = player.GetCurrencyMgr().GetTotalCap(currency);
            if (cap && player.GetCurrencyMgr().GetCount(id) + count > cap)
            {
                return RESULT_CURRENCY_CAP;
            }
        }
        return RESULT_OK;
    }

    void PutInBags(Player& player, std::unique_ptr<Item> item)
    {
        ItemPosCountVec dest;
        InventoryResult const result = player.CanStoreItem(NULL_BAG, NULL_SLOT, dest, item.get(), false);
        if (result != EQUIP_ERR_OK)
        {
            sLog.outError("Item refund: no room for item %u of %s after the room test (%u), sent by mail",
                          item->GetEntry(), player.GetGuidStr().c_str(), uint32(result));
            item->SaveToDB();
            MailDraft(item->GetProto()->Name1, "").AddItem(item.release())
                .SendMailTo(&player, MailSender(&player, MAIL_STATIONERY_GM), MAIL_CHECK_MASK_COPIED);
            return;
        }

        player.ItemAddedQuestCheck(item->GetEntry(), item->GetCount());
        player.StoreItem(dest, item.release(), true);
    }
}

void ItemRefundHandlers::HandlePurchaseData(WorldSession& session, WorldPacket& recvData)
{
    Player* player = session.GetPlayer();
    Item* item = player->GetInventoryMgr().GetItemByGuid(ItemRefundPackets::ReadItem(recvData));

    Cost cost;
    if (!item || !PriceOf(*player, *item, cost))
    {
        return;
    }

    WorldPacket data;
    ItemRefundPackets::BuildInfo(data, item->GetObjectGuid(), item->GetRefund()->playedTime, Shown(cost));
    session.SendPacket(&data);
}

void ItemRefundHandlers::HandleRefund(WorldSession& session, WorldPacket& recvData)
{
    ObjectGuid const guid = ItemRefundPackets::ReadItem(recvData);
    Player* player = session.GetPlayer();
    Item* item = player->GetInventoryMgr().GetItemByGuid(guid);

    // Everything is checked before anything changes.
    Cost cost;
    std::vector<std::unique_ptr<Item>> made;
    Result result = RESULT_UNABLE;
    if (item && PriceOf(*player, *item, cost) && MayLeave(*player, *item) && IsInventorySaveable(*player) &&
        MakeItems(*player, cost, made))
    {
        result = CapsAllow(*player, cost);
        if (result == RESULT_OK)
        {
            result = RoomFor(*player, *item, made);
        }
    }
    if (result != RESULT_OK)
    {
        SendResult(session, guid, result, NULL);
        return;
    }

    // All that may refuse the refund is behind: from here each part of it happens. The right ends
    // and the item goes first, so that no part can be had twice.
    uint32 const itemGuid = item->GetGUIDLow();
    CharacterTransaction::Begin();
    item->EndRefund();
    player->DestroyItem(item->GetBagSlot(), item->GetSlot(), true);

    for (std::unique_ptr<Item>& returned : made)
    {
        PutInBags(*player, std::move(returned));
    }
    if (cost.money)
    {
        player->ModifyMoney(int64(cost.money));
    }
    for (Part const& part : cost.currencies)
    {
        if (part.id && sCurrencyTypesStore.LookupEntry(part.id))
        {
            // Given back, not earned: no week count, no season count and no gain multiplier.
            player->ModifyCurrencyCount(part.id, int32(part.count), false, false, true);
        }
    }

    // One transaction: the item's going and everything it gives back.
    player->SaveInventoryAndGoldToDB();
    player->_SaveCurrencies();
    CharacterTransaction::Commit();

    DEBUG_LOG("Item refund: %s returned item %u", player->GetGuidStr().c_str(), itemGuid);
    Cost const shown = Shown(cost);
    SendResult(session, guid, RESULT_OK, &shown);
}
