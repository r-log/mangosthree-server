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
 * @file VoidStorageHandlers.cpp
 * @brief The void storage requests: unlock, contents, swap and transfer.
 */

#include "VoidStorageHandlers.h"

#include "data/dbc/DBCStores.h"
#include "data/world/ObjectMgr.h"
#include "entities/player/inventory/VoidStorage.h"
#include "entities/item/Bag.h"
#include "entities/item/Item.h"
#include "entities/player/inventory/VoidStorageItemFacts.h"
#include "entities/player/interaction/TradeData.h"
#include "entities/player/Player.h"
#include "entities/player/inventory/InventoryMgr.h"
#include "entities/player/inventory/VoidStorageRules.h"
#include "persistence/characters/CharacterSaveRepository.h"
#include "persistence/characters/CharacterTransaction.h"
#include "persistence/characters/inventory/VoidStorageRepository.h"
#include "session/WorldSession.h"
#include "social/mail/Mail.h"
#include "session/packets/entities/VoidStoragePackets.h"
#include "Log/Log.h"
#include "Utilities/Errors.h"
#include "Opcodes.h"
#include "WorldPacket.h"

#include <map>
#include <memory>
#include <optional>
#include <set>
#include <utility>
#include <vector>

namespace
{
    /// The player, when a void storage npc of that guid is in reach and, if asked for, his storage
    /// is unlocked.
    Player* AtVoidStorage(WorldSession& session, ObjectGuid npc, bool unlocked)
    {
        Player* player = session.GetPlayer();
        if (!player->GetNPCIfCanInteractWith(npc, UNIT_NPC_FLAG_VOID_STORAGE_BANKER) ||
            (unlocked && !player->HasFlag(PLAYER_FLAGS, PLAYER_FLAGS_VOID_STORAGE_UNLOCKED)))
        {
            DEBUG_LOG("WORLD: void storage request refused for %s at %s", player->GetGuidStr().c_str(), npc.GetString().c_str());
            return NULL;
        }
        return player;
    }

    void SendResult(WorldSession& session, VoidStorageRules::Result result)
    {
        WorldPacket data;
        VoidStoragePackets::BuildTransferResult(data, result);
        session.SendPacket(&data);
    }

    /// Whether every queued item is where it says it is. Player::_SaveInventory writes nothing
    /// otherwise, and the storage's rows must not be written without the items.
    bool IsInventorySaveable(Player& player)
    {
        for (Item* item : player.GetItemUpdateQueue())
        {
            if (item && item->GetState() != ITEM_REMOVED &&
                player.GetInventoryMgr().GetItemByPos(item->GetBagSlot(), item->GetSlot()) != item)
            {
                return false;
            }
        }
        return true;
    }

    VoidStorageRules::DepositFacts FactsOf(Player const& player, Item& item)
    {
        ItemPrototype const* proto = item.GetProto();
        ItemLimitCategoryEntry const* category =
            proto->ItemLimitCategory ? sItemLimitCategoryStore.LookupEntry(proto->ItemLimitCategory) : NULL;

        VoidStorageRules::DepositFacts facts = VoidStorageRules::ItemFacts(item, *proto, category);
        facts.carried = item.GetOwnerGuid() == player.GetObjectGuid() &&
                        InventoryMgr::IsInventoryPos(item.GetBagSlot(), item.GetSlot());
        facts.inTrade = player.GetTradeData() && player.GetTradeData()->HasItem(item.GetObjectGuid());
        return facts;
    }

    /// A held item made back into a soulbound item of the player's, in no bag yet and in no save
    /// queue, so that it may still be thrown away. Empty when it cannot be made.
    std::unique_ptr<Item> MakeItem(Player const& player, VoidStorageItem const& held)
    {
        std::unique_ptr<Item> item(Item::CreateItem(held.entry, 1, NULL, uint32(held.randomProperty)));
        if (!item)
        {
            return item;
        }

        // A template with random properties rolls one for an item made without; an item kept
        // without one comes back without one.
        if (!held.randomProperty && item->GetItemRandomPropertyId())
        {
            item->SetInt32Value(ITEM_FIELD_RANDOM_PROPERTIES_ID, 0);
            for (uint32 slot = PROP_ENCHANTMENT_SLOT_0; slot <= PROP_ENCHANTMENT_SLOT_4; ++slot)
            {
                item->ClearEnchantment(EnchantmentSlot(slot));
            }
        }
        item->SetUInt32Value(ITEM_FIELD_PROPERTY_SEED, held.suffixFactor);
        if (held.creator)
        {
            item->SetGuidValue(ITEM_FIELD_CREATOR, ObjectGuid(held.creator));
        }
        item->SetBinding(true);
        // Last: with an owner, a change queues the item for the save.
        item->SetOwnerGuid(player.GetObjectGuid());
        return item;
    }

    /// Whether the withdrawn items all fit the backpack and bags once the deposited ones are gone.
    bool FitsBags(Player& player, std::vector<Item*> const& leaving, std::vector<std::unique_ptr<Item>> const& arriving)
    {
        std::map<uint32, uint32> perEntry;
        std::vector<Item*> items;
        for (std::unique_ptr<Item> const& item : arriving)
        {
            items.push_back(item.get());
            ++perEntry[item->GetEntry()];
        }

        // Entries of one limit category that bounds how many are held count together, which the
        // checks below, each of one entry, would miss: refused.
        std::set<uint32> categories;
        for (auto const& [entry, count] : perEntry)
        {
            if (player.CanTakeMoreSimilarItems(entry, count) != EQUIP_ERR_OK)
            {
                return false;
            }
            uint32 const id = ObjectMgr::GetItemPrototype(entry)->ItemLimitCategory;
            ItemLimitCategoryEntry const* category = id ? sItemLimitCategoryStore.LookupEntry(id) : NULL;
            if (category && !(category->Flags & ITEM_LIMIT_CATEGORY_MODE_EQUIP) && !categories.insert(id).second)
            {
                return false;
            }
        }

        // The room test counts an item in a trade as gone; the deposits are none of them in one.
        for (Item* item : leaving)
        {
            item->SetInTrade(true);
        }
        bool const fits = player.CanStoreItems(items.data(), int(items.size())) == EQUIP_ERR_OK;
        for (Item* item : leaving)
        {
            item->SetInTrade(false);
        }
        return fits;
    }

    /// Takes a deposited item out of the bags for good, and answers what the storage keeps of it.
    VoidStorageItem TakeFromBags(Player& player, Item& item)
    {
        VoidStorageItem held;
        held.id = VoidStorageRepository::NextId();
        held.entry = item.GetEntry();
        held.creator = item.GetGuidValue(ITEM_FIELD_CREATOR).GetRawValue();
        held.randomProperty = item.GetItemRandomPropertyId();
        held.suffixFactor = item.GetItemSuffixFactor();

        player.DestroyItem(item.GetBagSlot(), item.GetSlot(), true);
        return held;
    }

    /// Puts a made item in the bags, which then own it. The transfer has tested the room for all of
    /// them and this takes the same slots in the same order; an item without one all the same comes
    /// by mail, as one does that finds no room at login.
    void PutInBags(Player& player, std::unique_ptr<Item> item)
    {
        ItemPosCountVec dest;
        InventoryResult const result = player.CanStoreItem(NULL_BAG, NULL_SLOT, dest, item.get(), false);
        if (result != EQUIP_ERR_OK)
        {
            sLog.outError("Void storage: no room for item %u of %s after the room test (%u), sent by mail",
                          item->GetEntry(), player.GetGuidStr().c_str(), uint32(result));
            item->SaveToDB();
            MailDraft(item->GetProto()->Name1, "").AddItem(item.release())
                .SendMailTo(&player, MailSender(&player, MAIL_STATIONERY_GM), MAIL_CHECK_MASK_COPIED);
            return;
        }

        player.ItemAddedQuestCheck(item->GetEntry(), 1);
        player.StoreItem(dest, item.release(), true);
    }

    VoidStorageRow RowOf(uint32 slot, VoidStorageItem const& held)
    {
        VoidStorageRow row;
        row.id = held.id;
        row.entry = held.entry;
        row.slot = slot;
        row.creator = held.creator;
        row.randomProperty = held.randomProperty;
        row.suffixFactor = held.suffixFactor;
        return row;
    }
}

void VoidStorageHandlers::HandleUnlock(WorldSession& session, WorldPacket& recvData)
{
    Player* player = AtVoidStorage(session, VoidStoragePackets::ReadUnlock(recvData), false);
    if (!player || player->HasFlag(PLAYER_FLAGS, PLAYER_FLAGS_VOID_STORAGE_UNLOCKED) ||
        player->GetMoney() < VoidStorageRules::UNLOCK_COST || !IsInventorySaveable(*player))
    {
        return;
    }

    player->ModifyMoney(-int64(VoidStorageRules::UNLOCK_COST));
    player->SetFlag(PLAYER_FLAGS, PLAYER_FLAGS_VOID_STORAGE_UNLOCKED);

    CharacterTransaction::Begin();
    player->SaveInventoryAndGoldToDB();
    CharacterSaveRepository::AddPlayerFlags(PLAYER_FLAGS_VOID_STORAGE_UNLOCKED, player->GetGUIDLow());
    CharacterTransaction::Commit();

    // The open window leaves its unlock page only when the contents arrive, and reads the player flag then.
    player->SendForcedObjectUpdate();
    WorldPacket data;
    VoidStoragePackets::BuildContents(data, player->GetInventoryMgr().GetVoidStorage().Items());
    session.SendPacket(&data);
}

void VoidStorageHandlers::HandleQuery(WorldSession& session, WorldPacket& recvData)
{
    Player* player = AtVoidStorage(session, VoidStoragePackets::ReadQuery(recvData), true);

    WorldPacket data;
    if (player)
    {
        VoidStoragePackets::BuildContents(data, player->GetInventoryMgr().GetVoidStorage().Items());
    }
    else
    {
        VoidStoragePackets::BuildFailed(data, VoidStorageRules::RESULT_INTERNAL_ERROR);
    }
    session.SendPacket(&data);
}

void VoidStorageHandlers::HandleSwap(WorldSession& session, WorldPacket& recvData)
{
    VoidStoragePackets::SwapRequest const request = VoidStoragePackets::ReadSwap(recvData);
    Player* player = AtVoidStorage(session, request.npc, true);

    std::optional<uint32> from;
    if (player)
    {
        from = player->GetInventoryMgr().GetVoidStorage().Move(request.item, request.slot);
    }

    WorldPacket data;
    if (!from)
    {
        VoidStoragePackets::BuildSwapResponse(data, 0, 0, 0, 0);
        session.SendPacket(&data);
        return;
    }

    // The item that had the slot, if any, now has the old one.
    uint64 other = 0;
    if (*from != request.slot)
    {
        if (VoidStorageItem const* displaced = player->GetInventoryMgr().GetVoidStorage().At(*from))
        {
            other = displaced->id;
        }

        CharacterTransaction::Begin();
        VoidStorageRepository::SetSlot(request.item, request.slot);
        if (other)
        {
            VoidStorageRepository::SetSlot(other, *from);
        }
        CharacterTransaction::Commit();
    }

    VoidStoragePackets::BuildSwapResponse(data, request.item, request.slot, other, *from);
    session.SendPacket(&data);
}

void VoidStorageHandlers::HandleTransfer(WorldSession& session, WorldPacket& recvData)
{
    using namespace VoidStorageRules;

    VoidStoragePackets::TransferRequest request;
    if (!VoidStoragePackets::ReadTransfer(recvData, request))
    {
        SendResult(session, RESULT_INTERNAL_ERROR);
        return;
    }

    Player* player = AtVoidStorage(session, request.npc, true);
    if (!player)
    {
        SendResult(session, RESULT_INTERNAL_ERROR);
        return;
    }

    // Everything is checked before anything changes.
    VoidStorage& storage = player->GetInventoryMgr().GetVoidStorage();
    std::vector<VoidStorageItem> coming;
    for (uint64 id : request.withdrawals)
    {
        std::optional<uint32> slot = storage.SlotOf(id);
        if (!slot)
        {
            SendResult(session, RESULT_INTERNAL_ERROR);
            return;
        }
        coming.push_back(*storage.At(*slot));
    }

    std::vector<Item*> leaving;
    for (uint64 guid : request.deposits)
    {
        Item* item = player->GetInventoryMgr().GetItemByGuid(ObjectGuid(guid));
        if (!item || !CanDeposit(FactsOf(*player, *item)))
        {
            SendResult(session, RESULT_INTERNAL_ERROR);
            return;
        }
        leaving.push_back(item);
    }

    TransferFacts facts;
    facts.deposits = request.deposits;
    facts.withdrawals = request.withdrawals;
    facts.stored = storage.Used();
    facts.money = player->GetMoney();
    Result result = CheckTransfer(facts);
    if (result == RESULT_OK && !IsInventorySaveable(*player))
    {
        result = RESULT_INTERNAL_ERROR;
    }
    std::vector<std::unique_ptr<Item>> arriving;
    if (result == RESULT_OK)
    {
        for (VoidStorageItem const& held : coming)
        {
            arriving.push_back(MakeItem(*player, held));
            if (!arriving.back())
            {
                result = RESULT_INTERNAL_ERROR;
                break;
            }
        }
    }
    if (result == RESULT_OK && !arriving.empty() && !FitsBags(*player, leaving, arriving))
    {
        result = RESULT_BAGS_FULL;
    }
    if (result != RESULT_OK)
    {
        SendResult(session, result);
        return;
    }

    // All that may refuse the transfer is behind: from here each part of it happens.

    // The deposits first: they free the bag slots the withdrawals may need.
    std::vector<VoidStorageItem> kept;
    for (Item* item : leaving)
    {
        kept.push_back(TakeFromBags(*player, *item));
    }

    std::vector<uint64> removed;
    for (size_t i = 0; i < coming.size(); ++i)
    {
        PutInBags(*player, std::move(arriving[i]));
        storage.Remove(coming[i].id);
        removed.push_back(coming[i].id);
    }

    // The transfer check counted the free slots with the withdrawn ones gone, so each has one.
    std::vector<VoidStorageSlot> added;
    for (VoidStorageItem const& held : kept)
    {
        std::optional<uint32> const slot = storage.Add(held);
        MANGOS_ASSERT(slot);
        added.push_back({ *slot, held });
    }

    if (!kept.empty())
    {
        player->ModifyMoney(-int64(DepositCost(kept.size())));
    }

    CharacterTransaction::Begin();
    player->SaveInventoryAndGoldToDB();
    for (uint64 id : removed)
    {
        VoidStorageRepository::Delete(id);
    }
    for (VoidStorageSlot const& entry : added)
    {
        VoidStorageRepository::Insert(player->GetGUIDLow(), RowOf(entry.slot, entry.item));
    }
    CharacterTransaction::Commit();

    WorldPacket data;
    VoidStoragePackets::BuildTransferChanges(data, added, removed);
    session.SendPacket(&data);
    SendResult(session, RESULT_OK);
}
