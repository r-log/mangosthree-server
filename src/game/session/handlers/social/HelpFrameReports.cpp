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

#include "session/handlers/social/HelpFrameReports.h"

namespace
{
    /// Reads `length` bytes of text with no terminator, the way the client's PutBytes writes a
    /// string whose length went out in the bits.
    std::string ReadText(ByteBuffer& packet, uint32 length)
    {
        if (packet.rpos() + length > packet.size())
        {
            throw ByteBufferException(false, packet.rpos(), length, packet.size());
        }

        return packet.ReadString(length);
    }

    /// Reads the position block the client's writer 0x696AB0 writes: float, float, float, u32 map
    /// id, float facing.
    HelpFrameLocation ReadLocation(ByteBuffer& packet)
    {
        HelpFrameLocation location;
        packet >> location.y >> location.z >> location.x;
        packet >> location.mapId;
        packet >> location.facing;
        return location;
    }
}

// CMSG_SUPPORT_TICKET_SUBMIT_BUG 0x2520 (writer 0x66FB20) and CMSG_SUGGESTION_SUBMIT 0x2512 (writer
// 0x66F990) write the same bytes after the opcode:
//   bits   text length, 12 bits (written as the high 8 bits, then the low 4 by 0x66AF20), padded to a byte
//   bytes  the text, the length above, no terminator
//   block  the position block of 0x696AB0: float y, float z, float x, u32 map id, float facing
HelpFrameTextReport ReadHelpFrameTextReport(ByteBuffer& packet)
{
    HelpFrameTextReport report;

    uint32 textLength = packet.ReadBits(12);
    packet.ResetBitReader();

    report.text = ReadText(packet, textLength);
    report.location = ReadLocation(packet);
    return report;
}

// CMSG_SUPPORT_TICKET_SUBMIT_COMPLAINT 0x2501 (writer 0x66FFA0), after the opcode:
//   bits   in this order: guid byte 5 present, 0, 1; comment length (12 bits); guid byte 3, 2, 4, 7
//          present; the report type (4 bits); guid byte 6 present; 24 bits in all, so no padding
//   bytes  the reported player's guid bytes 3, 5, 1, 2, 6, 0 (each only when its bit is set, each
//          written as byte ^ 1), then the comment text (no terminator), then guid bytes 7 and 4
//   block  the reporter's position block of 0x696AB0: float y, float z, float x, u32 map id, float facing
//   chat   the chat lines of 0x697DB0:
//            bits   the reported-line flag; the line count (22 bits); each line's length (13 bits); padded to a byte
//            lines  per line: u32 time, then its text with no terminator
//            tail   the reported line's index (u32) when the flag is set
// The type is the Lua ReportPlayer's first argument mapped at 0x8FA6B0: "spam" 0, "cheater" 1,
// "badplayername" 3, "badguildname" 6, "badarenaname" 9, "language" 10.
HelpFramePlayerReport ReadHelpFramePlayerReport(ByteBuffer& packet)
{
    HelpFramePlayerReport report;

    uint8 guidByte[8] = {0, 0, 0, 0, 0, 0, 0, 0};
    guidByte[5] = packet.ReadBit();
    guidByte[0] = packet.ReadBit();
    guidByte[1] = packet.ReadBit();
    uint32 commentLength = packet.ReadBits(12);
    guidByte[3] = packet.ReadBit();
    guidByte[2] = packet.ReadBit();
    guidByte[4] = packet.ReadBit();
    guidByte[7] = packet.ReadBit();
    report.type = packet.ReadBits(4);
    guidByte[6] = packet.ReadBit();
    packet.ResetBitReader();

    packet.ReadByteSeq(guidByte[3]);
    packet.ReadByteSeq(guidByte[5]);
    packet.ReadByteSeq(guidByte[1]);
    packet.ReadByteSeq(guidByte[2]);
    packet.ReadByteSeq(guidByte[6]);
    packet.ReadByteSeq(guidByte[0]);
    report.comment = ReadText(packet, commentLength);
    packet.ReadByteSeq(guidByte[7]);
    packet.ReadByteSeq(guidByte[4]);

    uint64 raw = 0;
    for (int i = 0; i < 8; ++i)
    {
        raw |= uint64(guidByte[i]) << (8 * i);
    }
    report.reported = ObjectGuid(raw);

    report.location = ReadLocation(packet);

    report.hasReportedLine = packet.ReadBit();
    uint32 lineCount = packet.ReadBits(22);
    if (lineCount > HELP_FRAME_MAX_CHAT_LINES)
    {
        throw ByteBufferException(false, packet.rpos(), lineCount, packet.size());
    }

    uint32 lineLength[HELP_FRAME_MAX_CHAT_LINES];
    for (uint32 i = 0; i < lineCount; ++i)
    {
        lineLength[i] = packet.ReadBits(13);
    }
    packet.ResetBitReader();

    for (uint32 i = 0; i < lineCount; ++i)
    {
        HelpFrameChatLine line;
        packet >> line.time;
        line.text = ReadText(packet, lineLength[i]);
        report.chatLines.push_back(line);
    }

    if (report.hasReportedLine)
    {
        packet >> report.reportedLine;
    }

    return report;
}

// CMSG_GM_LAG_REPORT 0x6726 (built in 0x9E6670 by the Lua GMReportLag, which sends its argument
// minus one), after the opcode: u32 lag type, u32 map id, then the player's position as three
// floats in the order the client's vector holds them.
HelpFrameLagReport ReadHelpFrameLagReport(ByteBuffer& packet)
{
    HelpFrameLagReport report;
    packet >> report.lagType;
    packet >> report.mapId;
    packet >> report.x >> report.y >> report.z;
    return report;
}
