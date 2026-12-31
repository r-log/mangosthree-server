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

#include "LootMgr.h"
#include "TailoringCloth.h"
#include "Log/Log.h"
#include "social/groups/Group.h"
#include "entities/creature/Creature.h"
#include "data/world/ObjectMgr.h"
#include "entities/item/Item.h"
#include "entities/player/Player.h"
#include "data/hooks/GameConfig.h"
#include "Utilities/Util.h"
#include "data/dbc/SharedDefines.h"
#include "data/dbc/DBCStores.h"
#include "entities/player/PlayerRegistry.h"
#include "entities/player/PlayerConditions.h"
#include "entities/player/quests/QuestStatusMgr.h"

#include <utility>
#include <vector>

static void ProcessLootTemplate(LootTemplate const& lootTemplate, Loot& loot, LootStore const& store, bool rate, uint8 groupId);
static bool HasQuestDropForPlayer(LootTemplate const& lootTemplate, LootTemplateMap const& store, Player const* player, uint8 groupId = 0);
static bool HasConditionalDropForPlayer(LootTemplate const& lootTemplate, LootTemplateMap const& store, Player const* player, WorldObject const* lootTarget, uint8 groupId = 0);


/**
 * @brief Checks whether a loot template contains quest loot visible to a player.
 *
 * @param store The loot store.
 * @param loot_id The loot template identifier.
 * @param player The player to evaluate.
 * @return true if the player can receive quest loot from the template; otherwise, false.
 */
bool HaveQuestLootForPlayer(LootStore const& store, uint32 loot_id, Player* player)
{
    LootTemplateMap::const_iterator tab = store.GetTemplates().find(loot_id);
    if (tab != store.GetTemplates().end())
        if (HasQuestDropForPlayer(*tab->second, store.GetTemplates(), player))
        {
            return true;
        }

    return false;
}

bool HaveConditionalLootForPlayer(LootStore const& store, uint32 loot_id, Player* player, WorldObject const* lootTarget)
{
    if (!player)
    {
        return false;
    }

    LootTemplateMap::const_iterator itr = store.GetTemplates().find(loot_id);
    if (itr == store.GetTemplates().end())
    {
        return false;
    }

    return HasConditionalDropForPlayer(*itr->second, store.GetTemplates(), player, lootTarget);
}

//
// --------- LootItem ---------
//

// Constructor, copies most fields from LootStoreItem and generates random count
LootItem::LootItem(LootStoreItem const& li)
{
    itemid      = li.itemid;
    type        = li.type;
    conditionId = li.conditionId;
    currency    = type == LOOT_ITEM_TYPE_CURRENCY;
    count       = urand(li.mincountOrRef, li.maxcount);     // constructor called for mincountOrRef > 0 only

    is_looted = 0;
    is_blocked = 0;
    is_underthreshold = 0;
    is_counted = 0;
    tailorCopy = 0;

    if (currency)
    {
        freeforall = false;
        needs_quest = false;
        randomSuffix = 0;
        randomPropertyId = 0;
        count = uint32(count * sGameConfig.getConfig(CONFIG_FLOAT_RATE_DROP_CURRENCY_AMOUNT));
    }
    else
    {
        ItemPrototype const* proto = ObjectMgr::GetItemPrototype(itemid);
        freeforall  = proto && (proto->Flags & ITEM_FLAG_PARTY_LOOT);
        needs_quest = li.needs_quest;
        randomSuffix = GenerateEnchSuffixFactor(itemid);
        randomPropertyId = Item::GenerateItemRandomPropertyId(itemid);
    }
}

/**
 * @brief Creates a loot item from explicit item values.
 *
 * @param itemid_ The item entry.
 * @param count_ The stack count.
 * @param randomPropertyId_ The random property identifier.
 */
LootItem::LootItem(uint32 itemid_, uint8 type_, uint32 count_, uint32 randomSuffix_, int32 randomPropertyId_)
{
    itemid      = itemid_;
    type        = type_;
    conditionId = 0;
    count       = count_;
    randomSuffix = randomSuffix_;
    randomPropertyId = randomPropertyId_;
    is_looted = 0;
    is_blocked = 0;
    is_underthreshold = 0;
    is_counted = 0;
    currency = type == LOOT_ITEM_TYPE_CURRENCY;
    needs_quest = false;
    tailorCopy = false;

    if (currency)
    {
        freeforall = false;
    }
    else
    {
        ItemPrototype const* proto = ObjectMgr::GetItemPrototype(itemid);
        freeforall  = proto && (proto->Flags & ITEM_FLAG_PARTY_LOOT);
    }
}

// Basic checks for player/item compatibility - if false no chance to see the item in the loot
bool LootItem::AllowedForPlayer(Player const* player, WorldObject const* lootTarget) const
{
    // DB conditions check
    if (conditionId && !IsPlayerMeetToCondition(conditionId, player, player->GetMap(), lootTarget, CONDITION_FROM_LOOT))
    {
        return false;
    }

    if (type == LOOT_ITEM_TYPE_ITEM)
    {
        ItemPrototype const* pProto = ObjectMgr::GetItemPrototype(itemid);
        if (!pProto)
        {
            return false;
        }

        // not show loot for not own team
        if ((pProto->Flags2 & ITEM_FLAG2_HORDE_ONLY) && player->GetTeam() != HORDE)
        {
            return false;
        }

        if ((pProto->Flags2 & ITEM_FLAG2_ALLIANCE_ONLY) && player->GetTeam() != ALLIANCE)
        {
            return false;
        }

        if (needs_quest)
        {
            // Checking quests for quest-only drop (check only quests requirements in this case)
            if (!player->HasQuestForItem(itemid))
            {
                return false;
            }
        }
        else
        {
            // Not quest only drop (check quest starting items for already accepted non-repeatable quests)
            if (pProto->StartQuest && player->GetQuestStatusMgr().GetQuestStatus(pProto->StartQuest) != QUEST_STATUS_NONE && !player->HasQuestForItem(itemid))
            {
                return false;
            }
        }
    }
    else if (type == LOOT_ITEM_TYPE_CURRENCY)
    {
        CurrencyTypesEntry const * currency = sCurrencyTypesStore.LookupEntry(itemid);
        if (!itemid)
        {
            return false;
        }

        if (!player->isGameMaster())
        {
            if (currency->CategoryID == CURRENCY_CATEGORY_META)
            {
                return false;
            }

            if (currency->CategoryID == CURRENCY_CATEGORY_ARCHAEOLOGY && !player->HasSkill(SKILL_ARCHAEOLOGY))
            {
                return false;
            }
        }
    }

    return true;
}

/**
 * @brief Gets the slot visibility type for shared-loot rules.
 *
 * @param permission The viewer's loot permission.
 * @param viewer The player viewing the loot.
 * @param lootTarget The looted world object.
 * @param condition_ok true if loot conditions were already validated.
 * @return The slot type visible to the viewer.
 */
LootSlotType LootItem::GetSlotTypeForSharedLoot(PermissionTypes permission, Player const* viewer, WorldObject const* lootTarget, bool condition_ok /*= false*/) const
{
    // ignore currencies, looted items, FFA (each player get own copy) and not allowed items
    if (currency || is_looted || freeforall || (conditionId && !condition_ok) || !AllowedForPlayer(viewer, lootTarget))
    {
        return MAX_LOOT_SLOT_TYPE;
    }

    switch (permission)
    {
        case ALL_PERMISSION:
            return LOOT_SLOT_NORMAL;
        case GROUP_PERMISSION:
            return (is_blocked || is_underthreshold) ? LOOT_SLOT_NORMAL : LOOT_SLOT_VIEW;
        case MASTER_PERMISSION:
            return !is_underthreshold ? LOOT_SLOT_MASTER : LOOT_SLOT_NORMAL;
        case OWNER_PERMISSION:
            return LOOT_SLOT_OWNER;
        default:
            return MAX_LOOT_SLOT_TYPE;
    }
}

//
// --------- Loot ---------
//

bool Loot::SuitsTeam(LootStoreItem const& item) const
{
    if (!m_lootTeam || item.type != LOOT_ITEM_TYPE_ITEM)
    {
        return true;
    }

    ItemPrototype const* proto = ObjectMgr::GetItemPrototype(item.itemid);
    return !proto || !(proto->Flags2 & (m_lootTeam == HORDE ? ITEM_FLAG2_ALLIANCE_ONLY : ITEM_FLAG2_HORDE_ONLY));
}

// Inserts the item into the loot (called by LootTemplate processors)
/**
 * @brief Adds a generated loot store item to the loot container.
 *
 * @param item The loot store item being inserted.
 */
void Loot::AddItem(LootStoreItem const& item)
{
    if (!SuitsTeam(item))
    {
        return;
    }

    if (item.needs_quest)                                   // Quest drop
    {
        if (m_questItems.size() < MAX_NR_QUEST_ITEMS)
        {
            m_questItems.push_back(LootItem(item));
        }
    }
    else if (items.size() < MAX_NR_LOOT_ITEMS)              // Non-quest drop
    {
        items.push_back(LootItem(item));

        // non-conditional one-player only items are counted here,
        // currencies are counter in FillCurrencyLoot,
        // free for all items are counted in FillFFALoot(),
        // non-ffa conditionals are counted in FillNonQuestNonFFANonCurrencyConditionalLoot()
        if (!item.conditionId && item.type == LOOT_ITEM_TYPE_ITEM)
        {
            ItemPrototype const* proto = ObjectMgr::GetItemPrototype(item.itemid);
            if (!proto || !(proto->Flags & ITEM_FLAG_PARTY_LOOT))
            {
                ++unlootedCount;
            }
        }
    }
}

// Calls processor of corresponding LootTemplate (which handles everything including references)
/**
 * @brief Fills a loot container from a loot template.
 *
 * @param loot_id The loot template identifier.
 * @param store The loot store to resolve the template from.
 * @param loot_owner The player receiving initial loot rights.
 * @param personal true for personal loot handling.
 * @param noEmptyError true to suppress missing-template errors.
 * @return true if loot processing succeeded; otherwise, false.
 */
bool Loot::FillLoot(uint32 loot_id, LootStore const& store, Player* loot_owner, bool personal, bool noEmptyError)
{
    // Must be provided
    if (!loot_owner)
    {
        return false;
    }

    LootTemplate const* tab = store.GetLootFor(loot_id);

    if (!tab)
    {
        if (!noEmptyError)
        {
            sLog.outErrorDb("Table '%s' loot id #%u used but it doesn't have records.", store.GetName(), loot_id);
        }
        return false;
    }

    items.reserve(MAX_NR_LOOT_ITEMS);
    m_questItems.reserve(MAX_NR_QUEST_ITEMS);

    // drop nothing only the other faction can use, unless someone of that faction shares the loot
    m_lootTeam = loot_owner->GetTeam();
    if (Group* pGroup = loot_owner->GetGroup())
    {
        for (GroupReference* itr = pGroup->GetFirstMember(); itr != NULL && !personal; itr = itr->next())
            if (itr->getSource() && itr->getSource()->GetTeam() != loot_owner->GetTeam())
            {
                m_lootTeam = 0;
            }
    }

    ProcessLootTemplate(*tab, *this, store, store.IsRatesAllowed(), 0);     // Processing is done there, callback via Loot::AddItem()

    // Setting access rights for group loot case
    Group* pGroup = loot_owner->GetGroup();
    if (!personal && pGroup)
    {
        for (GroupReference* itr = pGroup->GetFirstMember(); itr != NULL; itr = itr->next())
            if (Player* pl = itr->getSource())
            {
                FillNotNormalLootFor(pl);
            }
    }
    // ... for personal loot
    else
    {
        FillNotNormalLootFor(loot_owner);
    }

    if (&store == &LootTemplates_Creature)
    {
        std::vector<Player*> players;
        if (!personal && pGroup)
        {
            for (GroupReference* itr = pGroup->GetFirstMember(); itr != NULL; itr = itr->next())
                if (Player* pl = itr->getSource())
                {
                    players.push_back(pl);
                }
        }
        else
        {
            players.push_back(loot_owner);
        }
        AddTailorCloth(players);
    }

    return true;
}

/// Trade goods cloth, as the client's item table names it.
static bool IsCloth(LootItem const& item)
{
    ItemPrototype const* proto = item.type == LOOT_ITEM_TYPE_ITEM ? ObjectMgr::GetItemPrototype(item.itemid) : NULL;
    return proto && proto->Class == ITEM_CLASS_TRADE_GOODS && proto->SubClass == ITEM_SUBCLASS_CLOTH;
}

void Loot::AddSavedItem(LootItem const& item, uint32 ownerGuidLow)
{
    QuestItemMap* lists = item.currency ? &m_playerCurrencies : item.freeforall ? &m_playerFFAItems : NULL;
    if (lists)
    {
        QuestItemList*& mine = (*lists)[ownerGuidLow];
        if (!mine)
        {
            mine = new QuestItemList();
        }
        mine->push_back(QuestItem(uint8(items.size())));
    }
    items.push_back(item);
    ++unlootedCount;
}

void Loot::AddTailorCloth(std::vector<Player*> const& players)
{
    uint32 const rolled = uint32(items.size());             // the copies come after what the creature rolled
    uint8 copyOf[MAX_NR_LOOT_ITEMS] = {};                   // the slot of a stack's copy, 0 while it has none

    for (Player* player : players)
    {
        // only who is near enough for the kill's other group rewards
        if (m_lootTarget && !player->IsAtGroupRewardDistance(m_lootTarget))
        {
            continue;
        }

        std::vector<uint8> cloth;
        for (uint8 i = 0; i < rolled; ++i)
        {
            if (IsCloth(items[i]) && items[i].AllowedForPlayer(player, m_lootTarget))
            {
                cloth.push_back(i);
            }
        }

        // the skill as a loot condition reads it: the trained value, without bonuses
        if (cloth.empty() || !TailoringCloth::Extra(player->GetBaseSkillValue(SKILL_TAILORING), urand(0, 99),
                                                    uint32(cloth.size())))
        {
            continue;
        }

        for (uint8 stack : cloth)
        {
            if (!copyOf[stack])
            {
                if (items.size() + m_questItems.size() >= MAX_NR_LOOT_ITEMS)
                {
                    continue;                               // the client's window is full
                }
                LootItem copy = items[stack];
                copy.freeforall = true;                     // each winner takes his own, as of a party-wide item
                copy.tailorCopy = true;
                copy.conditionId = 0;
                copyOf[stack] = uint8(items.size());
                items.push_back(copy);
            }

            QuestItemList*& mine = m_playerFFAItems[player->GetGUIDLow()];
            if (!mine)
            {
                mine = new QuestItemList();
            }
            mine->push_back(QuestItem(copyOf[stack]));
            ++unlootedCount;
        }
    }
}

bool Loot::LeftForOtherTailorsOnly(uint32 guidLow) const
{
    if (gold)
    {
        return false;
    }

    uint32 extras = 0;
    for (std::pair<uint32 const, QuestItemList*> const& list : m_playerFFAItems)
    {
        for (QuestItem const& entry : *list.second)
        {
            if (items[entry.index].tailorCopy && !entry.is_looted)
            {
                if (list.first == guidLow)
                {
                    return false;
                }
                ++extras;
            }
        }
    }
    return extras && extras == unlootedCount;
}

/**
 * @brief Initializes non-standard loot views for a player.
 *
 * @param pl The player whose personal loot mappings are prepared.
 */
void Loot::FillNotNormalLootFor(Player* pl)
{
    uint32 plguid = pl->GetGUIDLow();

    QuestItemMap::const_iterator qmapitr = m_playerQuestItems.find(plguid);
    if (qmapitr == m_playerQuestItems.end())
    {
        FillQuestLoot(pl);
    }

    qmapitr = m_playerCurrencies.find(plguid);
    if (qmapitr == m_playerCurrencies.end())
    {
        FillCurrencyLoot(pl);
    }


    qmapitr = m_playerFFAItems.find(plguid);
    if (qmapitr == m_playerFFAItems.end())
    {
        FillFFALoot(pl);
    }

    qmapitr = m_playerNonQuestNonFFANonCurrencyConditionalItems.find(plguid);
    if (qmapitr == m_playerNonQuestNonFFANonCurrencyConditionalItems.end())
    {
        FillNonQuestNonFFANonCurrencyConditionalLoot(pl);
    }
}

QuestItemList* Loot::FillCurrencyLoot(Player* player)
{
    QuestItemList* ql = new QuestItemList();

    for (uint8 i = 0; i < items.size(); ++i)
    {
        LootItem& item = items[i];
        if (!item.is_looted && item.currency && item.AllowedForPlayer(player, m_lootTarget))
        {
            ql->push_back(QuestItem(i));
            ++unlootedCount;
        }
    }
    if (ql->empty())
    {
        delete ql;
        return NULL;
    }

    m_playerCurrencies[player->GetGUIDLow()] = ql;
    return ql;
}

/**
 * @brief Builds the free-for-all loot list for a player.
 *
 * @param player The player receiving the free-for-all view.
 * @return Pointer to the generated quest-item list, or NULL if empty.
 */
QuestItemList* Loot::FillFFALoot(Player* player)
{
    QuestItemList* ql = new QuestItemList();

    for (uint8 i = 0; i < items.size(); ++i)
    {
        LootItem& item = items[i];
        if (!item.is_looted && item.freeforall && !item.tailorCopy && item.AllowedForPlayer(player, m_lootTarget))
        {
            ql->push_back(QuestItem(i));
            ++unlootedCount;
        }
    }
    if (ql->empty())
    {
        delete ql;
        return NULL;
    }

    m_playerFFAItems[player->GetGUIDLow()] = ql;
    return ql;
}

/**
 * @brief Builds the quest loot list for a player.
 *
 * @param player The player receiving the quest loot view.
 * @return Pointer to the generated quest-item list, or NULL if empty.
 */
QuestItemList* Loot::FillQuestLoot(Player* player)
{
    if (items.size() == MAX_NR_LOOT_ITEMS)
    {
        return NULL;
    }
    QuestItemList* ql = new QuestItemList();

    for (uint8 i = 0; i < m_questItems.size(); ++i)
    {
        LootItem& item = m_questItems[i];
        if (!item.is_looted && item.AllowedForPlayer(player, m_lootTarget))
        {
            ql->push_back(QuestItem(i));

            // questitems get blocked when they first apper in a
            // player's quest vector
            //
            // increase once if one looter only, looter-times if free for all
            if (item.freeforall || !item.is_blocked)
            {
                ++unlootedCount;
            }

            item.is_blocked = true;

            if (items.size() + ql->size() == MAX_NR_LOOT_ITEMS)
            {
                break;
            }
        }
    }
    if (ql->empty())
    {
        delete ql;
        return NULL;
    }

    m_playerQuestItems[player->GetGUIDLow()] = ql;
    return ql;
}

/**
 * @brief Builds non-quest conditional loot entries for a player.
 *
 * @param player The player receiving the conditional loot view.
 * @return Pointer to the generated item list, or NULL if empty.
 */
QuestItemList* Loot::FillNonQuestNonFFANonCurrencyConditionalLoot(Player* player)
{
    QuestItemList* ql = new QuestItemList();

    for (uint8 i = 0; i < items.size(); ++i)
    {
        LootItem& item = items[i];
        if (!item.is_looted && !item.freeforall && !item.currency && item.conditionId && item.AllowedForPlayer(player, m_lootTarget))
        {
            ql->push_back(QuestItem(i));
            if (!item.is_counted)
            {
                ++unlootedCount;
                item.is_counted = true;
            }
        }
    }
    if (ql->empty())
    {
        delete ql;
        return NULL;
    }

    m_playerNonQuestNonFFANonCurrencyConditionalItems[player->GetGUIDLow()] = ql;
    return ql;
}

//===================================================

/**
 * @brief Notifies current looters that a loot item was removed.
 *
 * @param lootIndex The removed loot slot index.
 */
void Loot::NotifyItemRemoved(uint8 lootIndex)
{
    // notify all players that are looting this that the item was removed
    // convert the index to the slot the player sees
    GuidSet::iterator i_next;
    for (GuidSet::iterator i = m_playersLooting.begin(); i != m_playersLooting.end(); i = i_next)
    {
        i_next = i;
        ++i_next;
        if (Player* pl = sPlayerRegistry.Find(*i))
        {
            pl->SendNotifyLootItemRemoved(lootIndex);
        }
        else
        {
            m_playersLooting.erase(i);
        }
    }
}

/**
 * @brief Notifies current looters that loot money was removed.
 */
void Loot::NotifyMoneyRemoved()
{
    // notify all players that are looting this that the money was removed
    GuidSet::iterator i_next;
    for (GuidSet::iterator i = m_playersLooting.begin(); i != m_playersLooting.end(); i = i_next)
    {
        i_next = i;
        ++i_next;
        if (Player* pl = sPlayerRegistry.Find(*i))
        {
            pl->SendNotifyLootMoneyRemoved();
        }
        else
        {
            m_playersLooting.erase(i);
        }
    }
}

/**
 * @brief Notifies current looters that a quest loot item was removed.
 *
 * @param questIndex The removed quest loot index.
 */
void Loot::NotifyQuestItemRemoved(uint8 questIndex)
{
    // when a free for all questitem is looted
    // all players will get notified of it being removed
    // (other questitems can be looted by each group member)
    // bit inefficient but isnt called often

    GuidSet::iterator i_next;
    for (GuidSet::iterator i = m_playersLooting.begin(); i != m_playersLooting.end(); i = i_next)
    {
        i_next = i;
        ++i_next;
        if (Player* pl = sPlayerRegistry.Find(*i))
        {
            QuestItemMap::const_iterator pq = m_playerQuestItems.find(pl->GetGUIDLow());
            if (pq != m_playerQuestItems.end() && pq->second)
            {
                // find where/if the player has the given item in it's vector
                QuestItemList& pql = *pq->second;

                uint8 j;
                for (j = 0; j < pql.size(); ++j)
                    if (pql[j].index == questIndex)
                    {
                        break;
                    }

                if (j < pql.size())
                {
                    pl->SendNotifyLootItemRemoved(items.size() + j);
                }
            }
        }
        else
        {
            m_playersLooting.erase(i);
        }
    }
}

/**
 * @brief Generates random money loot within a configured range.
 *
 * @param minAmount The minimum money amount.
 * @param maxAmount The maximum money amount.
 */
void Loot::generateMoneyLoot(uint32 minAmount, uint32 maxAmount)
{
    if (maxAmount > 0)
    {
        if (maxAmount <= minAmount)
        {
            gold = uint32(maxAmount * sGameConfig.getConfig(CONFIG_FLOAT_RATE_DROP_MONEY));
        }
        else if ((maxAmount - minAmount) < 32700)
        {
            gold = uint32(urand(minAmount, maxAmount) * sGameConfig.getConfig(CONFIG_FLOAT_RATE_DROP_MONEY));
        }
        else
        {
            gold = uint32(urand(minAmount >> 8, maxAmount >> 8) * sGameConfig.getConfig(CONFIG_FLOAT_RATE_DROP_MONEY)) << 8;
        }
    }
}

/**
 * @brief Retrieves the loot item visible in a slot for a player.
 *
 * @param lootSlot The player-visible loot slot.
 * @param player The player looting.
 * @param qitem Receives quest loot metadata when applicable.
 * @param ffaitem Receives free-for-all loot metadata when applicable.
 * @param conditem Receives conditional loot metadata when applicable.
 * @return Pointer to the loot item, or NULL if unavailable.
 */
LootItem* Loot::LootItemInSlot(uint32 lootSlot, Player* player, QuestItem** qitem, QuestItem** ffaitem, QuestItem** conditem, QuestItem** currency)
{
    LootItem* item = NULL;
    bool is_looted = true;
    if (lootSlot >= items.size())
    {
        uint32 questSlot = lootSlot - items.size();
        QuestItemMap::const_iterator itr = m_playerQuestItems.find(player->GetGUIDLow());
        if (itr != m_playerQuestItems.end() && questSlot < itr->second->size())
        {
            QuestItem* qitem2 = &itr->second->at(questSlot);
            if (qitem)
            {
                *qitem = qitem2;
            }
            item = &m_questItems[qitem2->index];
            is_looted = qitem2->is_looted || item->is_looted;    // one for all is gone once anybody has it
        }
    }
    else
    {
        item = &items[lootSlot];
        is_looted = item->is_looted;

        // a currency, a party-wide and a conditional item are there only for who has them in his own list
        QuestItemMap const* lists = item->currency ? &m_playerCurrencies
                                    : item->freeforall ? &m_playerFFAItems
                                    : item->conditionId ? &m_playerNonQuestNonFFANonCurrencyConditionalItems : NULL;
        if (lists)
        {
            QuestItem** const found = item->currency ? currency : item->freeforall ? ffaitem : conditem;
            is_looted = true;
            QuestItemMap::const_iterator itr = lists->find(player->GetGUIDLow());
            if (itr != lists->end())
            {
                for (QuestItem& entry : *itr->second)
                {
                    if (entry.index == lootSlot)
                    {
                        if (found)
                        {
                            *found = &entry;
                        }
                        is_looted = entry.is_looted || item->is_looted;
                        break;
                    }
                }
            }
        }
    }

    if (is_looted)
    {
        return NULL;
    }

    return item;
}

/**
 * @brief Gets the maximum visible loot slot count for a player.
 *
 * @param player The player viewing the loot.
 * @return The number of visible loot slots.
 */
uint32 Loot::GetMaxSlotInLootFor(Player* player) const
{
    QuestItemMap::const_iterator itr = m_playerQuestItems.find(player->GetGUIDLow());
    return items.size() + (itr != m_playerQuestItems.end() ?  itr->second->size() : 0);
}

/**
 * @brief Checks whether the group contains a quest drop relevant to a player.
 *
 * @param player The player to test against.
 * @return true if a relevant quest drop exists; otherwise, false.
 */
static bool HasQuestDropForPlayer(LootTemplate::LootGroup const& group, Player const* player)
{
    for (LootStoreItemList::const_iterator i = group.GetExplicitlyChanced().begin(); i != group.GetExplicitlyChanced().end(); ++i)
        if (player->HasQuestForItem(i->itemid))
        {
            return true;
        }
    for (LootStoreItemList::const_iterator i = group.GetEqualChanced().begin(); i != group.GetEqualChanced().end(); ++i)
        if (player->HasQuestForItem(i->itemid))
        {
            return true;
        }
    return false;
}

// True if group includes at least 1 conditional entry available to the player
static bool HasConditionalDropForPlayer(LootTemplate::LootGroup const& group, Player const* player, WorldObject const* lootTarget)
{
    for (LootStoreItemList::const_iterator i = group.GetExplicitlyChanced().begin(); i != group.GetExplicitlyChanced().end(); ++i)
        if (i->conditionId && IsPlayerMeetToCondition(i->conditionId, player, player->GetMap(), lootTarget, CONDITION_FROM_LOOT))
        {
            return true;
        }
    for (LootStoreItemList::const_iterator i = group.GetEqualChanced().begin(); i != group.GetEqualChanced().end(); ++i)
        if (i->conditionId && IsPlayerMeetToCondition(i->conditionId, player, player->GetMap(), lootTarget, CONDITION_FROM_LOOT))
        {
            return true;
        }
    return false;
}

/**
 * @brief Processes the group and adds the rolled item to loot.
 *
 * @param loot The loot container being filled.
 */
static void ProcessLootGroup(LootTemplate::LootGroup const& group, Loot& loot)
{
    LootStoreItem const* item = group.Roll();
    // the other faction's item is rolled again, so the group still gives its drop
    for (uint32 again = 0; item && !loot.SuitsTeam(*item) && again < 100; ++again)
    {
        item = group.Roll();
    }

    if (item != NULL)
    {
        loot.AddItem(*item);
    }
}

/**
 * @brief Processes the template and appends rolled items to loot.
 *
 * @param loot The loot container being filled.
 * @param store The loot store owning the template.
 * @param rate true to apply loot rate modifiers.
 * @param groupId Optional specific group identifier for reference processing.
 */
static void ProcessLootTemplate(LootTemplate const& lootTemplate, Loot& loot, LootStore const& store, bool rate, uint8 groupId)
{
    if (groupId)                                            // Group reference uses own processing of the group
    {
        if (groupId > lootTemplate.GetGroups().size())
        {
            return;                                          // Error message already printed at loading stage
        }

        ProcessLootGroup(lootTemplate.GetGroups()[groupId - 1], loot);
        return;
    }

    // Rolling non-grouped items
    for (LootStoreItemList::const_iterator i = lootTemplate.GetEntries().begin() ; i != lootTemplate.GetEntries().end() ; ++i)
    {
        if (!i->Roll(rate))
        {
            continue;                                        // Bad luck for the entry
        }

        if (i->mincountOrRef < 0 && i->type == LOOT_ITEM_TYPE_ITEM)    // References processing
        {
            LootTemplate const* Referenced = LootTemplates_Reference.GetLootFor(-i->mincountOrRef);

            if (!Referenced)
            {
                continue;                                    // Error message already printed at loading stage
            }

            // Check condition
            if (i->conditionId && !IsPlayerMeetToCondition(i->conditionId, NULL, NULL, loot.GetLootTarget(), CONDITION_FROM_REFERING_LOOT))
            {
                continue;
            }

            for (uint32 loop = 0; loop < i->maxcount; ++loop) // Ref multiplicator
            {
                ProcessLootTemplate(*Referenced, loot, store, rate, i->group);
            }
        }
        else                                                // Plain entries (not a reference, not grouped)
        {
            loot.AddItem(*i);                                // Chance is already checked, just add
        }
    }

    // Now processing groups
    for (LootTemplate::LootGroups::const_iterator i = lootTemplate.GetGroups().begin() ; i != lootTemplate.GetGroups().end() ; ++i)
    {
        ProcessLootGroup(*i, loot);
    }
}

/**
 * @brief Checks whether the template contains a quest drop relevant to a player.
 *
 * @param store The loot template map used for references.
 * @param player The player to test against.
 * @param groupId Optional specific group identifier.
 * @return true if a relevant quest drop exists; otherwise, false.
 */
static bool HasQuestDropForPlayer(LootTemplate const& lootTemplate, LootTemplateMap const& store, Player const* player, uint8 groupId)
{
    if (groupId)                                            // Group reference
    {
        if (groupId > lootTemplate.GetGroups().size())
        {
            return false;                                    // Error message already printed at loading stage
        }
        return HasQuestDropForPlayer(lootTemplate.GetGroups()[groupId - 1], player);
    }

    // Checking non-grouped entries
    for (LootStoreItemList::const_iterator i = lootTemplate.GetEntries().begin() ; i != lootTemplate.GetEntries().end() ; ++i)
    {
        if (i->mincountOrRef < 0)                           // References processing
        {
            LootTemplateMap::const_iterator Referenced = store.find(-i->mincountOrRef);
            if (Referenced == store.end())
            {
                continue;                                    // Error message already printed at loading stage
            }
            if (HasQuestDropForPlayer(*Referenced->second, store, player, i->group))
            {
                return true;
            }
        }
        else if (player->HasQuestForItem(i->itemid))
        {
            return true;                                     // active quest drop found
        }
    }

    // Now checking groups
    for (LootTemplate::LootGroups::const_iterator i = lootTemplate.GetGroups().begin(); i != lootTemplate.GetGroups().end(); ++i)
        if (HasQuestDropForPlayer(*i, player))
        {
            return true;
        }

    return false;
}

// True if template includes at least 1 conditional entry available to the player
static bool HasConditionalDropForPlayer(LootTemplate const& lootTemplate, LootTemplateMap const& store, Player const* player, WorldObject const* lootTarget, uint8 groupId)
{
    if (!player)
    {
        return false;
    }

    if (groupId)                                            // Group reference
    {
        if (groupId > lootTemplate.GetGroups().size())
        {
            return false;                                    // Error message already printed at loading stage
        }
        return HasConditionalDropForPlayer(lootTemplate.GetGroups()[groupId - 1], player, lootTarget);
    }

    for (LootStoreItemList::const_iterator i = lootTemplate.GetEntries().begin(); i != lootTemplate.GetEntries().end(); ++i)
    {
        if (i->mincountOrRef < 0)                           // References
        {
            if (i->conditionId)
            {
                if (IsPlayerMeetToCondition(i->conditionId, player, player->GetMap(), lootTarget, CONDITION_FROM_REFERING_LOOT))
                {
                    return true;
                }

                continue;
            }

            LootTemplateMap::const_iterator Referenced = store.find(-i->mincountOrRef);
            if (Referenced == store.end())
            {
                continue;                                    // Error message already printed at loading stage
            }
            if (HasConditionalDropForPlayer(*Referenced->second, store, player, lootTarget, i->group))
            {
                return true;
            }
        }
        else if (i->conditionId && IsPlayerMeetToCondition(i->conditionId, player, player->GetMap(), lootTarget, CONDITION_FROM_LOOT))
        {
            return true;
        }
    }

    for (LootTemplate::LootGroups::const_iterator i = lootTemplate.GetGroups().begin(); i != lootTemplate.GetGroups().end(); ++i)
        if (HasConditionalDropForPlayer(*i, player, lootTarget))
        {
            return true;
        }

    return false;
}

PermissionTypes KillLoot::Permission(Player const& player, Creature const& creature)
{
    if (Group const* group = creature.GetGroupLootRecipient())
    {
        if (group != player.GetGroup())
        {
            return NONE_PERMISSION;
        }
        if (group->GetLootMethod() == FREE_FOR_ALL)
        {
            return ALL_PERMISSION;
        }
        if (group->GetLooterGuid() != player.GetObjectGuid())
        {
            return GROUP_PERMISSION;
        }
        return group->GetLootMethod() == MASTER_LOOT ? MASTER_PERMISSION : ALL_PERMISSION;
    }
    return creature.GetLootRecipient() == &player ? OWNER_PERMISSION : NONE_PERMISSION;
}

bool KillLoot::MayTake(Player const& player, Creature const& creature, LootItem const* item)
{
    // a living creature's pockets and a skinned corpse's loot are not the kill's
    if (creature.IsAlive() || creature.lootForSkin)
    {
        return true;
    }

    PermissionTypes const permission = Permission(player, creature);
    if (permission == NONE_PERMISSION)
    {
        return false;
    }

    // under master loot a slot at or over the threshold is the master's to give
    return !item || item->is_underthreshold || permission != GROUP_PERMISSION ||
           creature.GetGroupLootRecipient()->GetLootMethod() != MASTER_LOOT;
}
