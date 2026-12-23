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

#ifndef MANGOS_H_HELPFRAMEREPORTS
#define MANGOS_H_HELPFRAMEREPORTS

#include "Utilities/ByteBuffer.h"
#include "Utilities/ObjectGuid.h"
#include "Platform/Define.h"

#include <string>
#include <vector>

/// What the 4.3.4 client's help frame sends: the readers of its four reports, each following the
/// client's own writer in Wow.exe 15595 (the writer's address is above each reader in the .cpp).
/// Every reader throws ByteBufferException on a packet that ends early.

/// The reporter's place as the client's position block writes it (0x696AB0): three floats, the map
/// id, then the facing. On the wire the floats come in the order y, z, x: the writer 0x696AB0 puts
/// +8, +0xC, +4 of the block, and the player report's builder (0x8FA879..0x8FA8A8) fills +4, +8, +0xC
/// from the unit's position vector x, y, z.
struct HelpFrameLocation
{
    float y = 0.0f;
    float z = 0.0f;
    float x = 0.0f;
    uint32 mapId = 0;
    float facing = 0.0f;
};

/// A bug report (CMSG_SUPPORT_TICKET_SUBMIT_BUG) or a suggestion (CMSG_SUGGESTION_SUBMIT): the text
/// and where the reporter stood.
struct HelpFrameTextReport
{
    std::string text;
    HelpFrameLocation location;
};

/// One line of chat the client attaches to a player report: its time as the client keeps it and its text.
struct HelpFrameChatLine
{
    uint32 time = 0;
    std::string text;
};

/// A player report (CMSG_SUPPORT_TICKET_SUBMIT_COMPLAINT): who is reported, why, the reporter's
/// comment and place, and the chat lines around the report.
struct HelpFramePlayerReport
{
    ObjectGuid reported;
    uint32 type = 0;                    ///< 0 spam, 1 cheater, 3 bad player name, 6 bad guild name, 9 bad arena team name, 10 language
    std::string comment;
    HelpFrameLocation location;
    std::vector<HelpFrameChatLine> chatLines;
    bool hasReportedLine = false;       ///< the report names one of the chat lines
    uint32 reportedLine = 0;            ///< its position in `chatLines`
};

/// A lag report (CMSG_GM_LAG_REPORT): the kind of lag, the map and the reporter's position.
struct HelpFrameLagReport
{
    uint32 lagType = 0;                 ///< the Lua argument minus one: 0 to 2
    uint32 mapId = 0;
    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;
};

/// The most chat lines a player report holds: the client keeps 60 and sends the ones that are set.
constexpr uint32 HELP_FRAME_MAX_CHAT_LINES = 60;

/// Reads a bug report or a suggestion: both senders write the same bytes.
HelpFrameTextReport ReadHelpFrameTextReport(ByteBuffer& packet);

/// Reads a player report.
HelpFramePlayerReport ReadHelpFramePlayerReport(ByteBuffer& packet);

/// Reads a lag report.
HelpFrameLagReport ReadHelpFrameLagReport(ByteBuffer& packet);

#endif
