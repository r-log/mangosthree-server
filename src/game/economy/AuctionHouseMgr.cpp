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

#include "Utilities/Errors.h"
#include <memory>
#include <sstream>
#include <string>
#include <vector>
#include <map>
#include <atomic>
#include "AuctionHouseMgr.h"
#include "Database/DatabaseEnv.h"
#include "data/dbc/DBCStores.h"
#include "Utilities/ProgressBar.h"

#include "entities/item/Item.h"
#include "data/records/Language.h"
#include "Log/Log.h"
#include "data/world/ObjectMgr.h"
#include "entities/item/Bag.h"
#include "Utilities/ObjectGuid.h"
#include "entities/player/achievements/AchievementMgr.h"
#include "entities/player/Player.h"
#include "entities/player/PlayerRegistry.h"
#include "Time/GameTime.h"
#include "data/hooks/GameConfig.h"
#include "social/mail/Mail.h"
#include "persistence/characters/CharacterTransaction.h"
#include "persistence/characters/economy/AuctionRepository.h"
#include "persistence/characters/mail/MailRepository.h"
#include "persistence/login/AccountRepository.h"

#include "Utilities/Singleton.h"
#include "entities/player/PlayerSession.h"

/** \addtogroup auctionhouse
 * @{
 * \file
 */


/// Mails an outbid bidder their bid back, and tells the bidder when online.
static void SendAuctionOutbiddedMail(AuctionEntry* auction)
{
    ObjectGuid oldBidder_guid = ObjectGuid(HIGHGUID_PLAYER, auction->bidder);
    Player* oldBidder = sPlayerRegistry.Find(oldBidder_guid);

    uint32 oldBidder_accId = 0;
    if (!oldBidder)
    {
        oldBidder_accId = sObjectMgr.GetPlayerAccountIdByGUID(oldBidder_guid);
    }

    // old bidder exist
    if (oldBidder || oldBidder_accId)
    {
        std::ostringstream msgAuctionOutbiddedSubject;
        msgAuctionOutbiddedSubject << auction->itemTemplate << ":" << auction->itemRandomPropertyId << ":" << AUCTION_OUTBIDDED << ":" << auction->Id << ":" << auction->itemCount;

        if (oldBidder)
        {
            sAuctionNotices.BidderNotification(*oldBidder, auction);
        }

        MailDraft(msgAuctionOutbiddedSubject.str(), "")     // TODO: fix body
        .SetMoney(auction->bid)
        .SendMailTo(MailReceiver(oldBidder, oldBidder_guid), auction, MAIL_CHECK_MASK_COPIED);
    }
}

/// Mails a bidder their bid back when the auction ends because its seller is deleted.
static void SendAuctionSellerGoneMail(AuctionEntry* auction)
{
    ObjectGuid bidder_guid = ObjectGuid(HIGHGUID_PLAYER, auction->bidder);
    Player* bidder = sPlayerRegistry.Find(bidder_guid);

    if (bidder || sObjectMgr.GetPlayerAccountIdByGUID(bidder_guid))
    {
        std::ostringstream subject;
        subject << auction->itemTemplate << ":" << auction->itemRandomPropertyId << ":" << AUCTION_CANCELLED_TO_BIDDER << ":" << auction->Id << ":" << auction->itemCount;

        MailDraft(subject.str(), "")
        .SetMoney(auction->bid)
        .SendMailTo(MailReceiver(bidder, bidder_guid), auction, MAIL_CHECK_MASK_COPIED);
    }
}

/**
 * @brief Initializes the auction house manager.
 */
AuctionHouseMgr::AuctionHouseMgr()
{
}

/**
 * @brief Destroys the auction house manager and frees cached auction items.
 */
AuctionHouseMgr::~AuctionHouseMgr()
{
    for (ItemMap::const_iterator itr = mAitems.begin(); itr != mAitems.end(); ++itr)
    {
        delete itr->second;
    }
}

/**
 * @brief Retrieves the auction collection for a specific auction house entry.
 *
 * @param house The auction house entry.
 * @return Pointer to the auction collection serving that house.
 */
AuctionHouseObject* AuctionHouseMgr::GetAuctionsMap(AuctionHouseEntry const* house)
{
    if (sGameConfig.getConfig(CONFIG_BOOL_ALLOW_TWO_SIDE_INTERACTION_AUCTION))
    {
        return &mAuctions[AUCTION_HOUSE_NEUTRAL];
    }

    // team have linked auction houses
    switch (GetAuctionHouseTeam(house))
    {
        case ALLIANCE: return &mAuctions[AUCTION_HOUSE_ALLIANCE];
        case HORDE:    return &mAuctions[AUCTION_HOUSE_HORDE];
        default:       return &mAuctions[AUCTION_HOUSE_NEUTRAL];
    }
}



/**
 * @brief Calculates the auction deposit required for an item listing.
 *
 * @param entry The auction house entry containing deposit settings.
 * @param time The auction duration.
 * @param pItem The item being listed.
 * @return The required deposit amount.
 */
uint64 AuctionHouseMgr::GetAuctionDeposit(AuctionHouseEntry const* entry, uint32 time, Item* pItem)
{
    double deposit = float(pItem->GetProto()->SellPrice * pItem->GetCount() * (time / MIN_AUCTION_TIME));

    deposit = deposit * entry->DepositRate * 3.0f / 100.0f;

    float min_deposit = float(sGameConfig.getConfig(CONFIG_UINT32_AUCTION_DEPOSIT_MIN));

    if (deposit < min_deposit)
    {
        deposit = min_deposit;
    }

    return uint64(deposit * sGameConfig.getConfig(CONFIG_FLOAT_RATE_AUCTION_DEPOSIT));
}

namespace
{
    /**
     * @brief The gm.log line for a staff member winning an auction.
     *
     * Decoupling D7i: one body, two callers. The bidder who is ONLINE is answered from his
     * own session and writes the line in the same tick, as before; the bidder who is
     * OFFLINE needs his security level from the login database, and writes it from that
     * read's continuation. The text, its arguments and their order are the old ones.
     *
     * @param bidderAccId   The winning bidder's account id.
     * @param bidderName    The winning bidder's character name.
     * @param ownerGuid     The auction owner's guid (may be empty).
     * @param owner         The owner's Player when he is online, else NULL.
     * @param itemTemplate  The item entry that was won.
     * @param itemCount     How many of it.
     * @param bid           What was paid.
     */
    void WriteAuctionWonGmLog(uint32 bidderAccId, std::string const& bidderName, ObjectGuid ownerGuid,
                              Player* owner, uint32 itemTemplate, uint32 itemCount, uint64 bid)
    {
        std::string owner_name;
        if (owner)
        {
            owner_name = owner->GetName();
        }
        else if (ownerGuid && !sObjectMgr.GetPlayerNameByGUID(ownerGuid, owner_name))
        {
            owner_name = sObjectMgr.GetMangosStringForDBCLocale(LANG_UNKNOWN);
        }

        uint32 owner_accid = sObjectMgr.GetPlayerAccountIdByGUID(ownerGuid);

        sLog.outCommand(bidderAccId, "GM %s (Account: %u) won item in auction (Entry: %u Count: %u) and pay money: " UI64FMTD ". Original owner %s (Account: %u)",
                        bidderName.c_str(), bidderAccId, itemTemplate, itemCount, bid, owner_name.c_str(), owner_accid);
    }
}

// does not clear ram
/**
 * @brief Has the open transaction's failure drop the auction from memory.
 *
 * Its saved rows stay as they were and the next start reads them; until then nothing acts on what
 * memory holds of it.
 *
 * @param house The auction's house.
 * @param auctionId The auction.
 */
static void DropIfNotSaved(AuctionHouseEntry const* house, uint32 auctionId)
{
    CharacterTransaction::OnFailure([house, auctionId]
    {
        AuctionHouseObject* auctions = sAuctionMgr.GetAuctionsMap(house);
        AuctionEntry* auction = auctions->GetAuction(auctionId);
        if (!auction)
        {
            return;
        }

        if (Item* item = auction->itemGuidLow ? sAuctionMgr.GetAItem(auction->itemGuidLow) : nullptr)
        {
            sAuctionMgr.RemoveAItem(auction->itemGuidLow);
            delete item;
        }

        auctions->RemoveAuction(auctionId);
        delete auction;
    });
}

/**
 * @brief Sends the winning bidder mail for a completed auction.
 *
 * @param auction The completed auction entry.
 */
void AuctionHouseMgr::SendAuctionWonMail(AuctionEntry* auction)
{
    Item* pItem = GetAItem(auction->itemGuidLow);
    if (!pItem)
    {
        return;
    }

    ObjectGuid bidder_guid = ObjectGuid(HIGHGUID_PLAYER, auction->bidder);
    Player* bidder = sPlayerRegistry.Find(bidder_guid);

    uint32 bidder_accId = 0;

    ObjectGuid ownerGuid = ObjectGuid(HIGHGUID_PLAYER, auction->owner);
    Player* auction_owner = sPlayerRegistry.Find(ownerGuid);

    // data for gm.log
    if (sGameConfig.getConfig(CONFIG_BOOL_GM_LOG_TRADE))
    {
        if (bidder)
        {
            bidder_accId = bidder->GetSession()->GetAccountId();
            if (bidder->GetSession()->GetSecurity() > SEC_PLAYER)
            {
                WriteAuctionWonGmLog(bidder_accId, bidder->GetName(), ownerGuid, auction_owner,
                                     auction->itemTemplate, auction->itemCount, auction->bid);
            }
        }
        else
        {
            bidder_accId = sObjectMgr.GetPlayerAccountIdByGUID(bidder_guid);

            // The offline bidder's GM level is read asynchronously, for the gm.log line alone,
            // so the auction's own completion below does not wait for it. Everything the line
            // needs is captured by value, because `auction` may be gone when the answer arrives.
            if (bidder_accId)
            {
                const uint32 logAccId = bidder_accId;
                const ObjectGuid logBidderGuid = bidder_guid;
                const ObjectGuid logOwnerGuid = ownerGuid;
                const uint32 logItemTemplate = auction->itemTemplate;
                const uint32 logItemCount = auction->itemCount;
                const uint64 logBid = auction->bid;

                AccountRepository::QueryGmLevel(bidder_accId, [logAccId, logBidderGuid, logOwnerGuid, logItemTemplate, logItemCount, logBid](std::optional<int32> gmLevel)
                                          {
                                              // No row is AccountMgr::GetSecurity's own "return SEC_PLAYER",
                                              // and SEC_PLAYER writes nothing.
                                              if (!gmLevel || AccountTypes(*gmLevel) <= SEC_PLAYER)
                                              {
                                                  return;
                                              }

                                              std::string bidderName;
                                              if (!sObjectMgr.GetPlayerNameByGUID(logBidderGuid, bidderName))
                                              {
                                                  bidderName = sObjectMgr.GetMangosStringForDBCLocale(LANG_UNKNOWN);
                                              }

                                              // The owner may have logged in or out since; the name is
                                              // resolved from the registry again, exactly as it would have
                                              // been on the old same-tick path (C3).
                                              Player* owner = sPlayerRegistry.Find(logOwnerGuid);
                                              WriteAuctionWonGmLog(logAccId, bidderName, logOwnerGuid, owner,
                                                                   logItemTemplate, logItemCount, logBid);
                                          });
            }
        }
    }
    else if (!bidder)
    {
        bidder_accId = sObjectMgr.GetPlayerAccountIdByGUID(bidder_guid);
    }

    if (auction_owner)
    {
        sAuctionNotices.OwnerNotification(*auction_owner, auction);
    }

    // receiver exist
    if (bidder || bidder_accId)
    {
        std::ostringstream msgAuctionWonSubject;
        msgAuctionWonSubject << auction->itemTemplate << ":" << auction->itemRandomPropertyId << ":" << AUCTION_WON;

        std::ostringstream msgAuctionWonBody;
        msgAuctionWonBody.width(16);
        msgAuctionWonBody << std::right << std::hex << auction->owner;
        msgAuctionWonBody << std::dec << ":" << auction->bid << ":" << auction->buyout;
        DEBUG_LOG("AuctionWon body string : %s", msgAuctionWonBody.str().c_str());

        // set owner to bidder (to prevent delete item with sender char deleting)
        // owner in `data` will set at mail receive and item extracting
        MailRepository::SetMailedItemOwner(auction->itemGuidLow, auction->bidder);

        if (bidder)
        {
            sAuctionNotices.BidderNotification(*bidder, auction);
            // FIXME: for offline player need also
            bidder->GetAchievementMgr().UpdateAchievementCriteria(ACHIEVEMENT_CRITERIA_TYPE_WON_AUCTIONS, 1);
        }

        RemoveAItem(auction->itemGuidLow);                  // we have to remove the item, before we delete it !!
        auction->itemGuidLow = 0;                           // pending list will not use guid data

        // will delete item or place to receiver mail list
        MailDraft(msgAuctionWonSubject.str(), msgAuctionWonBody.str())
        .AddItem(pItem)
        .SendMailTo(MailReceiver(bidder, bidder_guid), auction, MAIL_CHECK_MASK_COPIED);
    }
    // receiver not exist
    else
    {
        MailRepository::DeleteDroppedItem(auction->itemGuidLow);
        RemoveAItem(auction->itemGuidLow);                  // we have to remove the item, before we delete it !!
        auction->itemGuidLow = 0;
        delete pItem;
    }
}

// call this method to send mail to auction owner, when auction is successful, it does not clear ram
/**
 * @brief Sends the successful sale mail to the auction owner.
 *
 * @param auction The completed auction entry.
 */
void AuctionHouseMgr::SendAuctionSuccessfulMail(AuctionEntry* auction)
{
    ObjectGuid owner_guid = ObjectGuid(HIGHGUID_PLAYER, auction->owner);
    Player* owner = sPlayerRegistry.Find(owner_guid);

    uint32 owner_accId = 0;
    if (!owner)
    {
        owner_accId = sObjectMgr.GetPlayerAccountIdByGUID(owner_guid);
    }

    // owner exist
    if (owner || owner_accId)
    {
        std::ostringstream msgAuctionSuccessfulSubject;
        msgAuctionSuccessfulSubject << auction->itemTemplate << ":" << auction->itemRandomPropertyId << ":" << AUCTION_SUCCESSFUL;

        std::ostringstream auctionSuccessfulBody;
        uint64 auctionCut = auction->GetAuctionCut();

        auctionSuccessfulBody.width(16);
        auctionSuccessfulBody << std::right << std::hex << auction->bidder;
        auctionSuccessfulBody << std::dec << ":" << auction->bid << ":" << auction->buyout;
        auctionSuccessfulBody << ":" << auction->deposit << ":" << auctionCut;

        DEBUG_LOG("AuctionSuccessful body string : %s", auctionSuccessfulBody.str().c_str());

        uint64 profit = auction->bid + auction->deposit - auctionCut;

        if (owner)
        {
            // FIXME: what do if owner offline
            owner->GetAchievementMgr().UpdateAchievementCriteria(ACHIEVEMENT_CRITERIA_TYPE_GOLD_EARNED_BY_AUCTIONS, profit);
            owner->GetAchievementMgr().UpdateAchievementCriteria(ACHIEVEMENT_CRITERIA_TYPE_HIGHEST_AUCTION_SOLD, auction->bid);
        }

        MailDraft(msgAuctionSuccessfulSubject.str(), auctionSuccessfulBody.str())
        .SetMoney(profit)
        .SendMailTo(MailReceiver(owner, owner_guid), auction, MAIL_CHECK_MASK_COPIED);
    }
}

// does not clear ram
/**
 * @brief Sends the expired auction mail returning the item to the owner.
 *
 * @param auction The expired auction entry.
 */
void AuctionHouseMgr::SendAuctionExpiredMail(AuctionEntry* auction)
{
    // return an item in auction to its owner by mail
    Item* pItem = GetAItem(auction->itemGuidLow);
    if (!pItem)
    {
        sLog.outError("Auction item (GUID: %u) not found, and lost.", auction->itemGuidLow);
        return;
    }

    ObjectGuid owner_guid = ObjectGuid(HIGHGUID_PLAYER, auction->owner);
    Player* owner = sPlayerRegistry.Find(owner_guid);

    uint32 owner_accId = 0;
    if (!owner)
    {
        owner_accId = sObjectMgr.GetPlayerAccountIdByGUID(owner_guid);
    }

    // owner exist
    if (owner || owner_accId)
    {
        std::ostringstream subject;
        subject << auction->itemTemplate << ":" << auction->itemRandomPropertyId << ":" << AUCTION_EXPIRED << ":" << auction->Id << ":" << auction->itemCount;

        if (owner)
        {
            sAuctionNotices.OwnerNotification(*owner, auction);
        }

        RemoveAItem(auction->itemGuidLow);                  // we have to remove the item, before we delete it !!
        auction->itemGuidLow = 0;

        // will delete item or place to receiver mail list
        MailDraft(subject.str(), "")                        // TODO: fix body
        .AddItem(pItem)
        .SendMailTo(MailReceiver(owner, owner_guid), auction, MAIL_CHECK_MASK_COPIED);
    }
    // owner not found
    else
    {
        MailRepository::DeleteDroppedItem(auction->itemGuidLow);
        RemoveAItem(auction->itemGuidLow);                  // we have to remove the item, before we delete it !!
        auction->itemGuidLow = 0;
        delete pItem;
    }
}

/**
 * @brief Loads auction items from the database into memory.
 */
void AuctionHouseMgr::LoadAuctionItems()
{
    std::vector<AuctionItemRow> rows = AuctionRepository::QueryAuctionItems();

    if (rows.empty())
    {
        BarGoLink bar(1);
        bar.step();
        sLog.outString();
        sLog.outString(">> Loaded 0 auction items");
        return;
    }

    BarGoLink bar(rows.size());

    uint32 count = 0;

    for (AuctionItemRow const& row : rows)
    {
        bar.step();

        uint32 item_guid        = row.itemGuid;
        uint32 item_template    = row.itemTemplate;

        ItemPrototype const* proto = ObjectMgr::GetItemPrototype(item_template);

        if (!proto)
        {
            sLog.outError("AuctionHouseMgr::LoadAuctionItems: Unknown item (GUID: %u id: #%u) in auction, skipped.", item_guid, item_template);
            continue;
        }

        Item* item = NewItemOrBag(proto);

        if (!item->LoadFromDB(item_guid, row.instance))
        {
            delete item;
            continue;
        }
        AddAItem(item);

        ++count;
    }

    sLog.outString();
    sLog.outString(">> Loaded %u auction items", count);
}

/**
 * @brief Loads auction listings from the database.
 */
void AuctionHouseMgr::LoadAuctions()
{
    std::optional<uint32> auctionCount = AuctionRepository::QueryAuctionCount();
    if (!auctionCount)
    {
        BarGoLink bar(1);
        bar.step();
        sLog.outString();
        sLog.outString(">> Loaded 0 auctions. DB table `auction` is empty.");
        return;
    }

    uint32 AuctionCount = *auctionCount;

    if (!AuctionCount)
    {
        BarGoLink bar(1);
        bar.step();
        sLog.outString();
        sLog.outString(">> Loaded 0 auctions. DB table `auction` is empty.");
        return;
    }

    std::vector<AuctionRow> auctions = AuctionRepository::QueryAuctions();
    if (auctions.empty())
    {
        BarGoLink bar(1);
        bar.step();
        sLog.outString();
        sLog.outString(">> Loaded 0 auctions. DB table `auction` is empty.");
        return;
    }

    BarGoLink bar(AuctionCount);

    typedef std::map<uint32, std::wstring> PlayerNames;
    PlayerNames playerNames;                                // caching for load time

    for (AuctionRow const& row : auctions)
    {
        bar.step();

        AuctionEntry* auction = new AuctionEntry;
        auction->Id = row.id;
        uint32 houseid  = row.houseId;
        auction->itemGuidLow = row.itemGuid;
        auction->itemTemplate = row.itemTemplate;
        auction->itemCount = row.itemCount;
        auction->itemRandomPropertyId = row.itemRandomPropertyId;
        auction->owner = row.owner;

        if (auction->owner)
        {
            std::wstring& plWName = playerNames[auction->owner];
            if (plWName.empty())
            {
                std::string plName;
                if (!sObjectMgr.GetPlayerNameByGUID(ObjectGuid(HIGHGUID_PLAYER, auction->owner), plName))
                {
                    plName = sObjectMgr.GetMangosStringForDBCLocale(LANG_UNKNOWN);
                }

                Utf8toWStr(plName, plWName);
            }

            auction->ownerName = plWName;
        }

        auction->buyout = row.buyout;
        auction->expireTime = time_t(row.expireTime);
        auction->moneyDeliveryTime = time_t(row.moneyDeliveryTime);
        auction->bidder = row.bidder;
        auction->bid = row.bid;
        auction->startbid = row.startBid;
        auction->deposit = row.deposit;
        auction->auctionHouseEntry = NULL;                  // init later

        if (auction->moneyDeliveryTime)
        {
            auction->itemGuidLow = 0;                       // must be 0 if auction delivery pending
        }
        else
        {
        // check if sold item exists for guid
        // and item_template in fact (GetAItem will fail if problematic in result check in AuctionHouseMgr::LoadAuctionItems)
        Item* pItem = GetAItem(auction->itemGuidLow);
        if (!pItem && !ObjectMgr::GetItemPrototype(auction->itemTemplate))
        {
            sLog.outError("Auction %u has an item (GUID: %u id: #%u) without a template, kept.", auction->Id, auction->itemGuidLow, auction->itemTemplate);
            delete auction;
            continue;
        }

        if (!pItem)
        {
            auction->DeleteFromDB();
            sLog.outError("Auction %u has not a existing item : %u, deleted", auction->Id, auction->itemGuidLow);
            delete auction;
            continue;
        }

        // overwrite by real item data
        if ((auction->itemTemplate != pItem->GetEntry()) ||
            (auction->itemCount != pItem->GetCount()) ||
            (auction->itemRandomPropertyId != pItem->GetItemRandomPropertyId()))
        {
            auction->itemTemplate = pItem->GetEntry();
            auction->itemCount    = pItem->GetCount();
            auction->itemRandomPropertyId = pItem->GetItemRandomPropertyId();

            AuctionRepository::SetItemData(auction->itemGuidLow, auction->itemTemplate, auction->itemCount, auction->itemRandomPropertyId);
            }
        }

        auction->auctionHouseEntry = sAuctionHouseStore.LookupEntry(houseid);

        if (!auction->auctionHouseEntry)
        {
            // need for send mail, use goblin auctionhouse
            auction->auctionHouseEntry = sAuctionHouseStore.LookupEntry(7);

            // Attempt send item back to owner
            std::ostringstream msgAuctionCanceledOwner;
            msgAuctionCanceledOwner << auction->itemTemplate << ":" << auction->itemRandomPropertyId << ":" << AUCTION_CANCELED << ":" << auction->Id << ":" << auction->itemCount;

            if (auction->itemGuidLow)
            {
                Item* pItem = GetAItem(auction->itemGuidLow);

                RemoveAItem(auction->itemGuidLow);
                auction->itemGuidLow = 0;

                // item will deleted or added to received mail list
                MailDraft(msgAuctionCanceledOwner.str(), "")// TODO: fix body
                .AddItem(pItem)
                .SendMailTo(MailReceiver(ObjectGuid(HIGHGUID_PLAYER, auction->owner)), auction, MAIL_CHECK_MASK_COPIED);
            }

            auction->DeleteFromDB();
            delete auction;

            continue;
        }

        GetAuctionsMap(auction->auctionHouseEntry)->AddAuction(auction);
    }

    sLog.outString();
    sLog.outString(">> Loaded %u auctions", AuctionCount);
}

/**
 * @brief Adds an auction item to the in-memory item cache.
 *
 * @param it The item to cache.
 */
void AuctionHouseMgr::AddAItem(Item* it)
{
    MANGOS_ASSERT(it);
    MANGOS_ASSERT(mAitems.find(it->GetGUIDLow()) == mAitems.end());
    mAitems[it->GetGUIDLow()] = it;
}

/**
 * @brief Removes an auction item from the in-memory item cache.
 *
 * @param id The low GUID of the cached item.
 * @return true if the item was removed; otherwise, false.
 */
bool AuctionHouseMgr::RemoveAItem(uint32 id)
{
    ItemMap::iterator i = mAitems.find(id);
    if (i == mAitems.end())
    {
        return false;
    }
    mAitems.erase(i);
    return true;
}

void AuctionHouseMgr::RemoveCharacter(uint32 lowguid)
{
    for (uint32 house = 0; house < MAX_AUCTION_HOUSE_TYPE; ++house)
    {
        AuctionHouseObject::AuctionEntryMap const auctions = mAuctions[house].GetAuctions();
        for (auto const& [id, auction] : auctions)
        {
            // A sold auction has its item in the winner's mail already.
            bool const pending = auction->moneyDeliveryTime != 0;

            if (auction->owner != lowguid)
            {
                if (!pending && auction->bid && auction->bidder == lowguid)
                {
                    auction->bidder = 0;
                    auction->bid = 0;
                    AuctionRepository::SetBid(id, 0, 0);
                }
                continue;
            }

            CharacterTransaction::Begin();

            if (!pending && auction->bid && auction->bidder)
            {
                SendAuctionSellerGoneMail(auction);
            }

            if (Item* item = GetAItem(auction->itemGuidLow))
            {
                RemoveAItem(auction->itemGuidLow);
                item->DeleteFromDB();
                delete item;
            }

            auction->DeleteFromDB();
            CharacterTransaction::Commit();
            mAuctions[house].RemoveAuction(id);
            delete auction;
        }
    }
}

/**
 * @brief Updates all auction house collections.
 */
void AuctionHouseMgr::Update()
{
    for (int i = 0; i < MAX_AUCTION_HOUSE_TYPE; ++i)
    {
        mAuctions[i].Update();
    }
}

/**
 * @brief Resolves the team associated with an auction house entry.
 *
 * @param house The auction house entry.
 * @return The team identifier, or 0 for neutral houses.
 */
uint32 AuctionHouseMgr::GetAuctionHouseTeam(AuctionHouseEntry const* house)
{
    // auction houses have faction field pointing to PLAYER,* factions,
    // but player factions not have filled team field, and hard go from faction value to faction_template value,
    // so more easy just sort by auction house ids
    switch (house->ID)
    {
        case 1: case 2: case 3:
            return ALLIANCE;
        case 4: case 5: case 6:
            return HORDE;
        case 7:
        default:
            return 0;                                       // neutral
    }
}

/**
 * @brief Determines which auction house entry a unit should access.
 *
 * @param unit The interacting unit.
 * @return Pointer to the selected auction house entry.
 */
AuctionHouseEntry const* AuctionHouseMgr::GetAuctionHouseEntry(Unit* unit)
{
    uint32 houseid = 1;                                     // dwarf auction house (used for normal cut/etc percents)

    if (!sGameConfig.getConfig(CONFIG_BOOL_ALLOW_TWO_SIDE_INTERACTION_AUCTION))
    {
        if (unit->GetTypeId() == TYPEID_UNIT)
        {
            // FIXME: found way for proper auctionhouse selection by another way
            // AuctionHouse.dbc have faction field with _player_ factions associated with auction house races.
            // but no easy way convert creature faction to player race faction for specific city
            uint32 factionTemplateId = unit->getFaction();
            switch (factionTemplateId)
            {
                case   12: houseid = 1; break;              // human
                case   29: houseid = 6; break;              // orc, and generic for horde
                case   55: houseid = 2; break;              // dwarf/gnome, and generic for alliance
                case   68: houseid = 4; break;              // undead
                case   80: houseid = 3; break;              // n-elf
                case  104: houseid = 5; break;              // trolls
                case  120: houseid = 7; break;              // booty bay, neutral
                case  474: houseid = 7; break;              // gadgetzan, neutral
                case  534: houseid = 2; break;              // Alliance Generic
                case  855: houseid = 7; break;              // everlook, neutral
                case 1604: houseid = 6; break;              // b-elfs,
                case 1638: houseid = 2; break;              // exodar, alliance
                default:                                    // for unknown case
                {
                    FactionTemplateEntry const* u_entry = sFactionTemplateStore.LookupEntry(factionTemplateId);
                    if (!u_entry)
                    {
                        houseid = 7;                         // goblin auction house
                    }
                    else if (u_entry->FactionGroup & FACTION_MASK_ALLIANCE)
                    {
                        houseid = 1;                         // human auction house
                    }
                    else if (u_entry->FactionGroup & FACTION_MASK_HORDE)
                    {
                        houseid = 6;                         // orc auction house
                    }
                    else
                    {
                        houseid = 7;                         // goblin auction house
                    }
                    break;
                }
            }
        }
        else if (Player* player = unit->ToPlayer())
        {
            if (player->GetAuctionAccessMode() > 0)
            {
                houseid = 7;
            }
            else
            {
                switch (player->GetTeam())
                {
                    case ALLIANCE: houseid = player->GetAuctionAccessMode() == 0 ? 1 : 6; break;
                    case HORDE:    houseid = player->GetAuctionAccessMode() == 0 ? 6 : 1; break;
                    default: break;
                }
            }
        }
    }

    return sAuctionHouseStore.LookupEntry(houseid);
}

/**
 * @brief Updates auction entries and expires finished auctions.
 */
void AuctionHouseObject::Update()
{
    time_t curTime = GameTime::GetGameTime();
    ///- Handle expired auctions
    for (AuctionEntryMap::iterator itr = AuctionsMap.begin(); itr != AuctionsMap.end();)
    {
        if (itr->second->moneyDeliveryTime)                 // pending auction
        {
            if (curTime > itr->second->moneyDeliveryTime)
            {
                CharacterTransaction::Begin();
                sAuctionMgr.SendAuctionSuccessfulMail(itr->second);
                itr->second->DeleteFromDB();
                CharacterTransaction::Commit();
                MANGOS_ASSERT(!itr->second->itemGuidLow);   // already removed or send in mail at won
                delete itr->second;
                AuctionsMap.erase(itr++);
                continue;
            }
        }
        else                                                // active auction
        {
            if (curTime > itr->second->expireTime)
            {
                ///- perform the transaction if there was bidder
                if (itr->second->bid)
                {
                    itr->second->AuctionBidWinning();
                }
                ///- cancel the auction if there was no bidder and clear the auction
                else
                {
                    CharacterTransaction::Begin();
                    sAuctionMgr.SendAuctionExpiredMail(itr->second);
                    itr->second->DeleteFromDB();
                    CharacterTransaction::Commit();
                    delete itr->second;
                    AuctionsMap.erase(itr++);
                    continue;
                }
            }
        }

        ++itr;
    }
}

/**
 * @brief Collects the auctions whose bidder is the player `bidderLow`, the pending sales left out.
 *
 * @param bidderLow The player's low guid.
 * @param out Receives the auctions, in the house's order.
 */
void AuctionHouseObject::CollectBidderItems(uint32 bidderLow, std::vector<AuctionEntry*>& out) const
{
    for (AuctionEntryMap::const_iterator itr = AuctionsMap.begin(); itr != AuctionsMap.end(); ++itr)
    {
        AuctionEntry* Aentry = itr->second;
        if (Aentry->moneyDeliveryTime)                      // skip pending sell auctions
        {
            continue;
        }
        if (Aentry->bidder == bidderLow)
        {
            out.push_back(Aentry);
        }
    }
}

/**
 * @brief Collects the auctions whose owner is the player `ownerLow`, the pending sales left out.
 *
 * @param ownerLow The player's low guid.
 * @param out Receives the auctions, in the house's order.
 */
void AuctionHouseObject::CollectOwnerItems(uint32 ownerLow, std::vector<AuctionEntry*>& out) const
{
    for (AuctionEntryMap::const_iterator itr = AuctionsMap.begin(); itr != AuctionsMap.end(); ++itr)
    {
        AuctionEntry* Aentry = itr->second;
        if (Aentry->moneyDeliveryTime)                      // skip pending sell auctions
        {
            continue;
        }
        if (Aentry->owner == ownerLow)
        {
            out.push_back(Aentry);
        }
    }
}

/**
 * @brief Comparator for sorted auction display.
 */
int AuctionEntry::CompareAuctionEntry(uint32 column, const AuctionEntry* auc, Player* viewPlayer) const
{
    switch (column)
    {
        case 0:                                             // level = 0
        {
            ItemPrototype const* itemProto1 = ObjectMgr::GetItemPrototype(itemTemplate);
            ItemPrototype const* itemProto2 = ObjectMgr::GetItemPrototype(auc->itemTemplate);
            if (!itemProto2 || !itemProto1)
            {
                return 0;
            }
            if (itemProto1->RequiredLevel < itemProto2->RequiredLevel)
            {
                return -1;
            }
            else if (itemProto1->RequiredLevel > itemProto2->RequiredLevel)
            {
                return +1;
            }
            break;
        }
        case 1:                                             // quality = 1
        {
            ItemPrototype const* itemProto1 = ObjectMgr::GetItemPrototype(itemTemplate);
            ItemPrototype const* itemProto2 = ObjectMgr::GetItemPrototype(auc->itemTemplate);
            if (!itemProto2 || !itemProto1)
            {
                return 0;
            }
            if (itemProto1->Quality < itemProto2->Quality)
            {
                return -1;
            }
            else if (itemProto1->Quality > itemProto2->Quality)
            {
                return +1;
            }
            break;
        }
        case 2:                                             // buyoutthenbid = 2
            if (buyout != auc->buyout)
            {
                if (buyout < auc->buyout)
                {
                    return -1;
                }
                else if (buyout > auc->buyout)
                {
                    return +1;
                }
            }
            else
            {
                if (bid < auc->bid)
                {
                    return -1;
                }
                else if (bid > auc->bid)
                {
                    return +1;
                }
            }
            break;
        case 3:                                             // duration = 3
            if (expireTime < auc->expireTime)
            {
                return -1;
            }
            else if (expireTime > auc->expireTime)
            {
                return +1;
            }
            break;
        case 4:                                             // status = 4
            if (bidder < auc->bidder)
            {
                return -1;
            }
            else if (bidder > auc->bidder)
            {
                return +1;
            }
            break;
        case 5:                                             // name = 5
        {
            ItemPrototype const* itemProto1 = ObjectMgr::GetItemPrototype(itemTemplate);
            ItemPrototype const* itemProto2 = ObjectMgr::GetItemPrototype(auc->itemTemplate);
            if (!itemProto2 || !itemProto1)
            {
                return 0;
            }

            int32 loc_idx = viewPlayer->GetSession()->GetSessionDbLocaleIndex();

            std::string name1 = itemProto1->Name1;
            sObjectMgr.GetItemLocaleStrings(itemProto1->ItemId, loc_idx, &name1);

            std::string name2 = itemProto2->Name1;
            sObjectMgr.GetItemLocaleStrings(itemProto2->ItemId, loc_idx, &name2);

            std::wstring wname1, wname2;
            Utf8toWStr(name1, wname1);
            Utf8toWStr(name2, wname2);
            return wname1.compare(wname2);
        }
        case 6:                                             // minbidbuyout = 6
        {
            uint64 bid1 = bid ? bid : startbid;
            uint64 bid2 = auc->bid ? auc->bid : auc->startbid;

            if (bid1 != bid2)
            {
                if (bid1 < bid2)
                {
                    return -1;
                }
                else if (bid1 > bid2)
                {
                    return +1;
                }
            }
            else
            {
                if (buyout < auc->buyout)
                {
                    return -1;
                }
                else if (buyout > auc->buyout)
                {
                    return +1;
                }
            }

            break;
        }
        case 7:                                             // seller = 7
            return ownerName.compare(auc->ownerName);
        case 8:                                             // bid = 8
        {
            uint64 bid1 = bid ? bid : startbid;
            uint64 bid2 = auc->bid ? auc->bid : auc->startbid;

            if (bid1 < bid2)
            {
                return -1;
            }
            else if (bid1 > bid2)
            {
                return +1;
            }
            break;
        }
        case 9:                                             // quantity = 9
        {
            if (itemCount < auc->itemCount)
            {
                return -1;
            }
            else if (itemCount > auc->itemCount)
            {
                return +1;
            }
            break;
        }
        case 10:                                            // buyout = 10
            if (buyout < auc->buyout)
            {
                return -1;
            }
            else if (buyout > auc->buyout)
            {
                return +1;
            }
            break;
        case 11:                                            // unused = 11
        default:
            break;
    }

    return 0;
}

bool AuctionSorter::operator()(const AuctionEntry* auc1, const AuctionEntry* auc2) const
{
    if (m_sort[0] == MAX_AUCTION_SORT)                      // not sorted
    {
        return false;
    }

    for (uint32 i = 0; i < MAX_AUCTION_SORT; ++i)
    {
        if (m_sort[i] == MAX_AUCTION_SORT)                  // end of sort
        {
            return false;
        }

        int res = auc1->CompareAuctionEntry(m_sort[i] & ~AUCTION_SORT_REVERSED, auc2, m_viewPlayer);
        // "equal" by used column
        if (res == 0)
        {
            continue;
        }
        // less/greater and normal/reversed ordered
        return (res < 0) == ((m_sort[i] & AUCTION_SORT_REVERSED) == 0);
    }

    return false;                                           // "equal" by all sorts
}

/**
 * @brief Selects the auctions of the filtered public browse list.
 *
 * @param player The player requesting the list.
 * @param wsearchedname The search string in wide-character form.
 * @param listfrom The starting result offset.
 * @param levelmin The minimum required item level filter.
 * @param levelmax The maximum required item level filter.
 * @param usable Whether only usable items should be listed.
 * @param inventoryType The inventory type filter.
 * @param itemClass The item class filter.
 * @param itemSubClass The item subclass filter.
 * @param quality The minimum quality filter.
 * @param isFull True to select every listed auction, unfiltered.
 * @param selected Receives the selected auctions, in the list's order: at most 50 from `listfrom` unless `isFull`.
 * @param totalcount Receives the total number of matching entries.
 */
void SelectAuctionItems(Player& player, std::vector<AuctionEntry*> const& auctions, std::wstring const& wsearchedname, uint32 listfrom, uint32 levelmin,
        uint32 levelmax, uint32 usable, uint32 inventoryType, uint32 itemClass, uint32 itemSubClass, uint32 quality, bool isFull, std::vector<AuctionEntry*>& selected, uint32& totalcount)
{
    int loc_idx = player.GetSession()->GetSessionDbLocaleIndex();

    for (std::vector<AuctionEntry*>::const_iterator itr = auctions.begin(); itr != auctions.end(); ++itr)
    {
        AuctionEntry* Aentry = *itr;
        if (Aentry->moneyDeliveryTime)
        {
            continue;
        }
        Item* item = sAuctionMgr.GetAItem(Aentry->itemGuidLow);
        if (!item)
        {
            continue;
        }

        if (isFull)
        {
            selected.push_back(Aentry);
        }
        else
        {
            ItemPrototype const* proto = item->GetProto();

            if (itemClass != 0xffffffff && proto->Class != itemClass)
            {
                continue;
            }

            if (itemSubClass != 0xffffffff && proto->SubClass != itemSubClass)
            {
                continue;
            }

            if (inventoryType != 0xffffffff && proto->InventoryType != inventoryType)
            {
                continue;
            }

            if (quality != 0xffffffff && proto->Quality < quality)
            {
                continue;
            }

            if (levelmin != 0x00 && (proto->RequiredLevel < levelmin || (levelmax != 0x00 && proto->RequiredLevel > levelmax)))
            {
                continue;
            }

            if (usable != 0x00)
            {
                if (player.CanUseItem(item) != EQUIP_ERR_OK)
                {
                    continue;
                }

                if (proto->Class == ITEM_CLASS_RECIPE)
                {
                    if (SpellEntry const* spell = sSpellStore.LookupEntry(proto->Spells[0].SpellId))
                    {
                        SpellEffectEntry const* spellEff = spell->GetSpellEffect(EFFECT_INDEX_0);
                        if (!spellEff)
                        {
                            continue;
                        }

                        if (player.HasSpell(spellEff->EffectTriggerSpell))
                        {
                            continue;
                        }
                    }
                }
            }

            std::string name = proto->Name1;
            sObjectMgr.GetItemLocaleStrings(proto->ItemId, loc_idx, &name);

            if (!wsearchedname.empty() && !Utf8FitTo(name, wsearchedname))
            {
                continue;
            }

            if (selected.size() < 50 && totalcount >= listfrom)
            {
                selected.push_back(Aentry);
            }
        }

        ++totalcount;
    }
}

/**
 * @brief Collects the pending sales of the player `ownerLow`: its sold auctions whose money is on the
 * way.
 *
 * @param ownerLow The player's low guid.
 * @param out Receives the auctions, in the house's order.
 */
void AuctionHouseObject::CollectPendingSales(uint32 ownerLow, std::vector<AuctionEntry*>& out) const
{
    for (AuctionEntryMap::const_iterator itr = AuctionsMap.begin(); itr != AuctionsMap.end(); ++itr)
    {
        AuctionEntry* Aentry = itr->second;
        if (!Aentry->moneyDeliveryTime)                     // skip not pending auctions
        {
            continue;
        }
        if (Aentry->owner == ownerLow)
        {
            out.push_back(Aentry);
        }
    }
}

/**
 * @brief Creates and stores a new auction from a player's item.
 *
 * @param auctionHouseEntry The target auction house entry.
 * @param newItem The item being auctioned.
 * @param etime The requested auction duration.
 * @param bid The starting bid.
 * @param buyout The buyout price.
 * @param deposit The deposit amount.
 * @param pl The player creating the auction.
 * @return Pointer to the created auction entry.
 */
AuctionEntry* AuctionHouseObject::AddAuction(AuctionHouseEntry const* auctionHouseEntry, Item* newItem, uint32 etime, uint64 bid, uint64 buyout, uint64 deposit, Player* pl /*= NULL*/)
{
    uint32 auction_time = uint32(etime * sGameConfig.getConfig(CONFIG_FLOAT_RATE_AUCTION_TIME));

    AuctionEntry* AH = new AuctionEntry;
    AH->Id = sObjectMgr.GenerateAuctionID();
    AH->itemGuidLow = newItem->GetObjectGuid().GetCounter();
    AH->itemTemplate = newItem->GetEntry();
    AH->itemCount = newItem->GetCount();
    AH->itemRandomPropertyId = newItem->GetItemRandomPropertyId();
    AH->owner = pl ? pl->GetGUIDLow() : 0;

    if (pl)
    {
        Utf8toWStr(pl->GetName(), AH->ownerName);
    }

    AH->startbid = bid;
    AH->bidder = 0;
    AH->bid = 0;
    AH->buyout = buyout;
    AH->expireTime = time(NULL) + auction_time;
    AH->moneyDeliveryTime = 0;
    AH->deposit = deposit;
    AH->auctionHouseEntry = auctionHouseEntry;

    AddAuction(AH);

    sAuctionMgr.AddAItem(newItem);

    CharacterTransaction::Begin();
    DropIfNotSaved(auctionHouseEntry, AH->Id);

    newItem->SaveToDB();
    AH->SaveToDB();

    if (pl)
    {
        pl->SaveInventoryAndGoldToDB();
    }

    CharacterTransaction::Commit();

    return AH;
}

/**
 * @brief Computes the auction house cut for the final bid.
 *
 * @return The auction house cut amount.
 */
uint64 AuctionEntry::GetAuctionCut() const
{
    return uint64(auctionHouseEntry->ConsignmentRate * bid * sGameConfig.getConfig(CONFIG_FLOAT_RATE_AUCTION_CUT) / 100.0f);
}

/// the sum of outbid is (1% from current bid)*5, if bid is very small, it is 1c
uint64 AuctionEntry::GetAuctionOutBid() const
{
    uint64 outbid = (bid / 100) * 5;
    if (!outbid)
    {
        outbid = 1;
    }
    return outbid;
}

/**
 * @brief Deletes this auction entry from the character database.
 */
void AuctionEntry::DeleteFromDB() const
{
    AuctionRepository::Delete(Id);
}

/**
 * @brief Saves this auction entry to the character database.
 */
void AuctionEntry::SaveToDB() const
{
    AuctionRow row;
    row.id                   = Id;
    row.houseId              = auctionHouseEntry->ID;
    row.itemGuid             = itemGuidLow;
    row.itemTemplate         = itemTemplate;
    row.itemCount            = itemCount;
    row.itemRandomPropertyId = itemRandomPropertyId;
    row.owner                = owner;
    row.buyout               = buyout;
    row.expireTime           = (uint64)expireTime;
    row.moneyDeliveryTime    = (uint64)moneyDeliveryTime;
    row.bidder               = bidder;
    row.bid                  = bid;
    row.startBid             = startbid;
    row.deposit              = deposit;
    AuctionRepository::Insert(row);
}

/**
 * @brief Finalizes a winning auction bid and completes the sale.
 *
 * @param newbidder The winning bidder, if online.
 */
void AuctionEntry::AuctionBidWinning(Player* newbidder)
{
    moneyDeliveryTime = time(NULL) + HOUR;

    // The item's mail with the sale: neither is saved without the other.
    CharacterTransaction::Begin();
    DropIfNotSaved(auctionHouseEntry, Id);
    AuctionRepository::SetWon(Id, (uint64)moneyDeliveryTime, bidder, bid);
    if (newbidder)
    {
        newbidder->SaveInventoryAndGoldToDB();
    }
    sAuctionMgr.SendAuctionWonMail(this);
    CharacterTransaction::Commit();
}

/**
 * @brief Updates the current bid and handles buyout completion if reached.
 *
 * @param newbid The new bid amount.
 * @param newbidder The player placing the bid.
 * @return true if the auction remains active after the update; otherwise, false.
 */
bool AuctionEntry::UpdateBid(uint64 newbid, Player* newbidder /*=NULL*/)
{
    Player* auction_owner = owner ? sPlayerRegistry.Find(ObjectGuid(HIGHGUID_PLAYER, owner)) : NULL;

    // bid can't be greater buyout
    if (buyout && newbid > buyout)
    {
        newbid = buyout;
    }

    // One transaction with the outbid bidder's refund.
    CharacterTransaction::Begin();
    DropIfNotSaved(auctionHouseEntry, Id);

    if (newbidder && newbidder->GetGUIDLow() == bidder)
    {
        newbidder->ModifyMoney(-int64(newbid - bid));
    }
    else
    {
        if (newbidder)
        {
            newbidder->ModifyMoney(-int64(newbid));
        }

        if (bidder)                                     // return money to old bidder if present
        {
            SendAuctionOutbiddedMail(this);
        }
    }

    bidder = newbidder ? newbidder->GetGUIDLow() : 0;
    bid = newbid;

    if ((newbid < buyout) || (buyout == 0))                 // bid
    {
        if (auction_owner)
        {
            sAuctionNotices.OwnerNotification(*auction_owner, this);
        }

        // after this update we should save player's money ...
        AuctionRepository::SetBid(Id, bidder, bid);
        if (newbidder)
        {
            newbidder->SaveInventoryAndGoldToDB();
        }
        CharacterTransaction::Commit();
        return true;
    }
    else                                                    // buyout
    {
        AuctionBidWinning(newbidder);
        CharacterTransaction::Commit();
        return false;
    }
}

/** @} */

namespace
{
    std::atomic<AuctionNotices*> s_auctionNoticesInstalled(NULL);

    AuctionNotices& BaseAuctionNotices()
    {
        static AuctionNotices notices;
        return notices;
    }
}

AuctionNotices::~AuctionNotices()
{
}

void AuctionNotices::OwnerNotification(Player& /*player*/, AuctionEntry* /*auction*/)
{
}

void AuctionNotices::BidderNotification(Player& /*player*/, AuctionEntry* /*auction*/)
{
}

AuctionNotices& AuctionNotices::Installed()
{
    AuctionNotices* notices = s_auctionNoticesInstalled.load(std::memory_order_acquire);
    return notices ? *notices : BaseAuctionNotices();
}

AuctionNotices* AuctionNotices::Install(AuctionNotices* notices)
{
    return s_auctionNoticesInstalled.exchange(notices, std::memory_order_acq_rel);
}
