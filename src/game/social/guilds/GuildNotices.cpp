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

#include "social/guilds/GuildNotices.h"

#include <atomic>

namespace
{
    std::atomic<GuildNotices*> s_guildNoticesInstalled(NULL);

    GuildNotices& BaseGuildNotices()
    {
        static GuildNotices notices;
        return notices;
    }
}

GuildNotices::~GuildNotices()
{
}

void GuildNotices::Event(Guild& /*guild*/, GuildEvents /*event*/, ObjectGuid /*guid*/, char const* /*str1*/, char const* /*str2*/, char const* /*str3*/)
{
}

void GuildNotices::Chat(Guild& /*guild*/, Player& /*speaker*/, std::string const& /*msg*/, uint32 /*language*/, bool /*officers*/)
{
}

void GuildNotices::AddonChat(Guild& /*guild*/, Player& /*speaker*/, std::string const& /*msg*/, std::string const& /*prefix*/, bool /*officers*/)
{
}

void GuildNotices::BankSlotsChanged(Guild const& /*guild*/, Player& /*player*/, uint8 /*tabId*/, std::vector<int32> const& /*slots*/, uint32 /*withdrawRemaining*/)
{
}

void GuildNotices::BankTabTextChanged(Guild& /*guild*/, uint8 /*tabId*/)
{
}

GuildNotices& GuildNotices::Installed()
{
    GuildNotices* notices = s_guildNoticesInstalled.load(std::memory_order_acquire);
    return notices ? *notices : BaseGuildNotices();
}

GuildNotices* GuildNotices::Install(GuildNotices* notices)
{
    return s_guildNoticesInstalled.exchange(notices, std::memory_order_acq_rel);
}
