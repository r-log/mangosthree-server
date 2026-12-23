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

#include "entities/player/Player.h"
#include "data/records/Language.h"
#include "Database/DatabaseEnv.h"
#include "Log/Log.h"
#include "entities/player/inventory/InventoryNotices.h"
#include "entities/object/UpdateMask.h"
#include "data/world/QuestDef.h"
#include "maps/grid/GridNotifiersImpl.h"
#include "data/world/ObjectMgr.h"
#include "entities/creature/Pet.h"
#include "Utilities/Util.h"
#include "social/friends/SocialMgr.h"
#include "entities/player/achievements/AchievementMgr.h"
#include "social/mail/Mail.h"
#include "data/dbc/DBCStores.h"
#include "data/dbc/DB2Stores.h"
#include "entities/creature/Vehicle.h"
#include "data/world/DisableMgr.h"

#include <cmath>

/**
 * @brief Removes a mail entry from the player's in-memory mailbox.
 *
 * @param id The message identifier to remove.
 */
void Player::RemoveMail(uint32 id)
{
    for (PlayerMails::iterator itr = m_mail.begin(); itr != m_mail.end(); ++itr)
    {
        if ((*itr)->messageID == id)
        {
            // do not delete item, because Player::removeMail() is called when returning mail to sender.
            m_mail.erase(itr);
            return;
        }
    }
}

/**
 * @brief Sends the result of a mail operation to the client.
 *
 * @param mailId The mail message identifier.
 * @param mailAction The mail action that was processed.
 * @param mailError The result code for the action.
 * @param equipError The equipment error code used for equip-related failures.
 * @param item_guid The related item GUID low part.
 * @param item_count The related item count.
 */
void Player::SendMailResult(uint32 mailId, MailResponseType mailAction, MailResponseResult mailError, uint32 equipError, uint32 item_guid, uint32 item_count)
{
    sInventoryNotices.MailResult(*this, mailId, mailAction, mailError, equipError, item_guid, item_count);
}

/**
 * @brief Notifies the client that new mail is available.
 */
void Player::SendNewMail()
{
    // deliver undelivered mail
    sInventoryNotices.MailReceived(*this);
}

/**
 * @brief Recalculates unread mail count and the next pending delivery time.
 */
void Player::UpdateNextMailTimeAndUnreads()
{
    // calculate next delivery time (min. from non-delivered mails
    // and recalculate unReadMail
    time_t cTime = time(NULL);
    m_nextMailDelivereTime = 0;
    unReadMails = 0;
    for (PlayerMails::iterator itr = m_mail.begin(); itr != m_mail.end(); ++itr)
    {
        if ((*itr)->deliver_time > cTime)
        {
            if (!m_nextMailDelivereTime || m_nextMailDelivereTime > (*itr)->deliver_time)
            {
                m_nextMailDelivereTime = (*itr)->deliver_time;
            }
        }
        else if (((*itr)->checked & MAIL_CHECK_MASK_READ) == 0)
        {
            ++unReadMails;
        }
    }
}

/**
 * @brief Tracks a newly scheduled mail delivery time.
 *
 * @param deliver_time The time when the mail should be delivered.
 */
void Player::AddNewMailDeliverTime(time_t deliver_time)
{
    if (deliver_time <= time(NULL))                         // ready now
    {
        ++unReadMails;
        SendNewMail();
    }
    else                                                    // not ready and no have ready mails
    {
        if (!m_nextMailDelivereTime || m_nextMailDelivereTime > deliver_time)
        {
            m_nextMailDelivereTime =  deliver_time;
        }
    }
}


/**
 * @brief Finds a mail entry by message identifier.
 *
 * @param id The message identifier to search for.
 * @return The matching mail entry, or null if none exists.
 */
Mail* Player::GetMail(uint32 id)
{
    for (PlayerMails::iterator itr = m_mail.begin(); itr != m_mail.end(); ++itr)
    {
        if ((*itr)->messageID == id)
        {
            return (*itr);
        }
    }
    return NULL;
}

Item* Player::GetMItem(uint32 id)
{
    ItemMap::const_iterator itr = mMitems.find(id);
    return itr != mMitems.end() ? itr->second : NULL;
}

void Player::AddMItem(Item* it)
{
    MANGOS_ASSERT(it);
    // ASSERT deleted, because items can be added before loading
    mMitems[it->GetGUIDLow()] = it;
}

int Player::GetAuctionAccessMode() const
{
    return m_ExtraFlags & PLAYER_EXTRA_AUCTION_ENEMY ? -1 : (m_ExtraFlags & PLAYER_EXTRA_AUCTION_NEUTRAL ? 1 : 0);
}

void Player::SetAuctionAccessMode(int state)
{
    m_ExtraFlags &= ~(PLAYER_EXTRA_AUCTION_ENEMY | PLAYER_EXTRA_AUCTION_NEUTRAL);

    if (state < 0)
    {
        m_ExtraFlags |= PLAYER_EXTRA_AUCTION_ENEMY;
    }
    else if (state > 0)
    {
        m_ExtraFlags |= PLAYER_EXTRA_AUCTION_NEUTRAL;
    }
}

void Player::AddMail(Mail* mail)
{
    m_mail.push_front(mail);   // for call from WorldSession::SendMailTo
}

bool Player::RemoveMItem(uint32 id)
{
    return mMitems.erase(id) ? true : false;
}
