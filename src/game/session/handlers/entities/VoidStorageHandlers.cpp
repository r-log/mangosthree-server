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
#include "entities/player/Player.h"
#include "entities/player/inventory/InventoryMgr.h"
#include "entities/player/inventory/VoidStorageRules.h"
#include "persistence/characters/CharacterSaveRepository.h"
#include "persistence/characters/CharacterTransaction.h"
#include "persistence/characters/inventory/VoidStorageRepository.h"
#include "session/WorldSession.h"
#include "session/packets/entities/VoidStoragePackets.h"
#include "Log/Log.h"
#include "Opcodes.h"
#include "WorldPacket.h"

#include <map>
#include <memory>
#include <optional>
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

        VoidStorageRules::DepositFacts facts;
        facts.carried = item.GetOwnerGuid() == player.GetObjectGuid() &&
                        InventoryMgr::IsInventoryPos(item.GetBagSlot(), item.GetSlot());
        facts.inTrade = item.IsInTrade();
        facts.hasLoot = item.HasGeneratedLoot();
        facts.wrapped = item.HasFlag(ITEM_FIELD_FLAGS, ITEM_DYNFLAG_WRAPPED);
        facts.stackable = proto->Stackable != 1;
        facts.bound = item.IsSoulBound() || item.IsBoundByEnchant();
        facts.letter = item.HasFlag(ITEM_FIELD_FLAGS, ITEM_DYNFLAG_READABLE);
        facts.filledBag = item.IsBag() && !static_cast<Bag&>(item).IsEmpty();
        facts.damaged = item.GetUInt32Value(ITEM_FIELD_DURABILITY) != item.GetUInt32Value(ITEM_FIELD_MAXDURABILITY);
        facts.usedCharges = !item.HasMaxCharges();
        facts.questBound = proto->Bonding == BIND_QUEST_ITEM;
        if (proto->ItemLimitCategory)
        {
            ItemLimitCategoryEntry const* category = sItemLimitCategoryStore.LookupEntry(proto->ItemLimitCategory);
            facts.limitedCategory = !category || !(category->Flags & ITEM_LIMIT_CATEGORY_MODE_EQUIP);
        }
        facts.unique = proto->MaxCount >= 1;
        facts.lootable = proto->Flags & ITEM_FLAG_LOOTABLE;
        facts.conjured = proto->Flags & ITEM_FLAG_CONJURED;
        facts.holiday = proto->HolidayId != 0;
        facts.timed = item.GetUInt32Value(ITEM_FIELD_DURATION) > 0;
        return facts;
    }

    /// Whether the withdrawn items all fit the backpack and bags once the deposited ones are gone.
    bool FitsBags(Player& player, std::vector<Item*> const& leaving, std::vector<VoidStorageItem> const& coming)
    {
        std::map<uint32, uint32> perEntry;
        std::vector<std::unique_ptr<Item>> arriving;
        std::vector<Item*> items;
        for (VoidStorageItem const& held : coming)
        {
            // Made for no one, so that it joins no save queue; it only asks for room.
            arriving.emplace_back(Item::CreateItem(held.entry, 1));
            if (!arriving.back())
            {
                return false;
            }
            items.push_back(arriving.back().get());
            ++perEntry[held.entry];
        }

        for (auto const& [entry, count] : perEntry)
        {
            if (player.CanTakeMoreSimilarItems(entry, count) != EQUIP_ERR_OK)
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

    /// Makes a soulbound item of a held one in the bags. False, nothing made, when no slot takes it.
    bool PutInBags(Player& player, VoidStorageItem const& held)
    {
        ItemPosCountVec dest;
        if (player.CanStoreNewItem(NULL_BAG, NULL_SLOT, dest, held.entry, 1) != EQUIP_ERR_OK)
        {
            return false;
        }

        Item* item = Item::CreateItem(held.entry, 1, &player, uint32(held.randomProperty));
        if (!item)
        {
            return false;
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

        player.ItemAddedQuestCheck(held.entry, 1);
        player.StoreItem(dest, item, true);
        return true;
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
    // The client waits for no answer: it reads the player flag.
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
}

void VoidStorageHandlers::HandleQuery(WorldSession& session, WorldPacket& recvData)
{
    Player* player = AtVoidStorage(session, VoidStoragePackets::ReadQuery(recvData), true);

    WorldPacket data;
    if (player)
    {
        VoidStoragePackets::BuildContents(data, player->GetVoidStorage().Items());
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
        from = player->GetVoidStorage().Move(request.item, request.slot);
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
        if (VoidStorageItem const* displaced = player->GetVoidStorage().At(*from))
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
    VoidStorage& storage = player->GetVoidStorage();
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
    facts.stored = storage.Count();
    facts.money = player->GetMoney();
    Result result = CheckTransfer(facts);
    if (result == RESULT_OK && !IsInventorySaveable(*player))
    {
        result = RESULT_INTERNAL_ERROR;
    }
    if (result == RESULT_OK && !coming.empty() && !FitsBags(*player, leaving, coming))
    {
        result = RESULT_BAGS_FULL;
    }
    if (result != RESULT_OK)
    {
        SendResult(session, result);
        return;
    }

    // The deposits first: they free the bag slots the withdrawals may need.
    std::vector<VoidStorageItem> kept;
    for (Item* item : leaving)
    {
        kept.push_back(TakeFromBags(*player, *item));
    }

    // A held item leaves the storage only once it is in the bags.
    std::vector<uint64> removed;
    for (VoidStorageItem const& held : coming)
    {
        if (PutInBags(*player, held))
        {
            storage.Remove(held.id);
            removed.push_back(held.id);
        }
        else
        {
            sLog.outError("VoidStorageHandlers: %s: no bag slot for withdrawn item %u, it stays stored",
                          player->GetGuidStr().c_str(), held.entry);
        }
    }

    std::vector<VoidStorageSlot> added;
    for (VoidStorageItem const& held : kept)
    {
        if (std::optional<uint32> slot = storage.Add(held))
        {
            added.push_back({ *slot, held });
        }
        else
        {
            sLog.outError("VoidStorageHandlers: %s: no storage slot for deposited item %u", player->GetGuidStr().c_str(), held.entry);
        }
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
