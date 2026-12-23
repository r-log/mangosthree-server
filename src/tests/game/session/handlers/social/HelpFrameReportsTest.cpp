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

/// The help frame's four reports as the session reads them: the bytes are the ones the 4.3.4 client's
/// own writers put out (Wow.exe 15595: 0x66FB20 bug, 0x66F990 suggestion, 0x66FFA0 player report,
/// 0x9E6670 lag report), laid out here by hand from those writers' bit and byte order, so a reader
/// that agrees with itself but not with the client fails.

#include "support/TestHarness.h"
#include "Utilities/ByteBuffer.h"
#include "session/handlers/social/HelpFrameReports.h"

#include <cstring>
#include <string>
#include <vector>

namespace
{
    ByteBuffer Wire(std::vector<uint8> const& bytes)
    {
        ByteBuffer buffer;
        buffer.append(bytes.data(), bytes.size());
        return buffer;
    }

    std::vector<uint8> Join(std::vector<uint8> first, std::vector<uint8> const& second)
    {
        first.insert(first.end(), second.begin(), second.end());
        return first;
    }

    std::vector<uint8> Text(char const* text)
    {
        return std::vector<uint8>(text, text + std::strlen(text));
    }

    // The position block of 0x696AB0 with (1.0, 2.0, 3.0), map 1 and facing 0.5.
    std::vector<uint8> BlockOne()
    {
        return { 0x00, 0x00, 0x80, 0x3F,  0x00, 0x00, 0x00, 0x40,  0x00, 0x00, 0x40, 0x40,
                 0x01, 0x00, 0x00, 0x00,  0x00, 0x00, 0x00, 0x3F };
    }
}

// 0x66FB20: 12 length bits (high 8 bits, then low 4) padded to two bytes, the text, the position block.
TEST(HelpFrameReports_BugReportBytes)
{
    ByteBuffer packet = Wire(Join(Join({ 0x00, 0x40 }, Text("door")), BlockOne()));

    HelpFrameTextReport const report = ReadHelpFrameTextReport(packet);

    CHECK_STR(report.text, "door");
    CHECK_EQ(report.location.y, 1.0f);
    CHECK_EQ(report.location.z, 2.0f);
    CHECK_EQ(report.location.x, 3.0f);
    CHECK_EQ(report.location.mapId, uint32(1));
    CHECK_EQ(report.location.facing, 0.5f);
    CHECK_EQ(packet.rpos(), packet.size());
}

// 0x66F990 writes what 0x66FB20 writes: length 9 is 0x00, 0x90; a map id above 255 reads whole.
TEST(HelpFrameReports_SuggestionBytes)
{
    std::vector<uint8> location = { 0x00, 0x00, 0xE0, 0x40,  0x00, 0x00, 0x00, 0x41,  0x00, 0x00, 0x10, 0x41,
                                    0x12, 0x02, 0x00, 0x00,  0x00, 0x00, 0x00, 0x40 };
    ByteBuffer packet = Wire(Join(Join({ 0x00, 0x90 }, Text("more bags")), location));

    HelpFrameTextReport const report = ReadHelpFrameTextReport(packet);

    CHECK_STR(report.text, "more bags");
    CHECK_EQ(report.location.y, 7.0f);
    CHECK_EQ(report.location.z, 8.0f);
    CHECK_EQ(report.location.x, 9.0f);
    CHECK_EQ(report.location.mapId, uint32(530));
    CHECK_EQ(report.location.facing, 2.0f);
    CHECK_EQ(packet.rpos(), packet.size());
}

// A text of 4095 bytes, the longest the 12 length bits hold: 0xFF, 0xF0.
TEST(HelpFrameReports_BugReportOfTheLongestText)
{
    std::string longest(4095, 'x');
    ByteBuffer packet = Wire(Join(Join({ 0xFF, 0xF0 }, Text(longest.c_str())), BlockOne()));

    HelpFrameTextReport const report = ReadHelpFrameTextReport(packet);

    CHECK_EQ(report.text.size(), size_t(4095));
    CHECK_EQ(report.location.mapId, uint32(1));
}

// 0x66FFA0: guid bytes 0x11 to 0x88 (low byte first) all present, type 10, comment "hello", two chat
// lines, the second one reported. Bits: 1,1,1 | 000000000101 | 1,1,1,1 | 1010 | 1 = 0xE0 0x0B 0xF5.
TEST(HelpFrameReports_PlayerReportBytes)
{
    std::vector<uint8> bytes = {
        0xE0, 0x0B, 0xF5,                                   // bits: guid mask, comment length, type
        0x45, 0x67, 0x23, 0x32, 0x76, 0x10,                 // guid bytes 3, 5, 1, 2, 6, 0 (each ^ 1)
        'h', 'e', 'l', 'l', 'o',                            // the comment
        0x89, 0x54,                                         // guid bytes 7, 4 (each ^ 1)
    };
    bytes = Join(bytes, BlockOne());
    bytes = Join(bytes, { 0x80, 0x00, 0x04, 0x00, 0x30, 0x01, 0x00 });  // flag, 22-bit count 2, lengths 3 and 2
    bytes = Join(bytes, { 0x64, 0x00, 0x00, 0x00, 'a', 'b', 'c' });
    bytes = Join(bytes, { 0xC8, 0x00, 0x00, 0x00, 'h', 'i' });
    bytes = Join(bytes, { 0x01, 0x00, 0x00, 0x00 });        // the reported line's index
    ByteBuffer packet = Wire(bytes);

    HelpFramePlayerReport const report = ReadHelpFramePlayerReport(packet);

    CHECK(report.reported.GetRawValue() == uint64(0x8877665544332211ULL));
    CHECK_EQ(report.type, uint32(10));
    CHECK_STR(report.comment, "hello");
    CHECK_EQ(report.location.y, 1.0f);
    CHECK_EQ(report.location.mapId, uint32(1));
    CHECK_EQ(report.location.facing, 0.5f);
    REQUIRE(report.chatLines.size() == 2);
    CHECK_EQ(report.chatLines[0].time, uint32(100));
    CHECK_STR(report.chatLines[0].text, "abc");
    CHECK_EQ(report.chatLines[1].time, uint32(200));
    CHECK_STR(report.chatLines[1].text, "hi");
    CHECK(report.hasReportedLine);
    CHECK_EQ(report.reportedLine, uint32(1));
    CHECK_EQ(packet.rpos(), packet.size());
}

// The same report with one guid byte (0x01 in byte 1), type 0, no comment and no chat lines: the clear
// mask bits take no bytes, the empty comment takes none, and no index follows without the flag.
TEST(HelpFrameReports_PlayerReportOfOneGuidByteAndNoChat)
{
    std::vector<uint8> bytes = { 0x20, 0x00, 0x00,          // bits: only guid byte 1 is present
                                 0x00 };                    // guid byte 1 (0x01 ^ 1)
    bytes = Join(bytes, { 0x00, 0x00, 0x80, 0x40,  0x00, 0x00, 0xA0, 0x40,  0x00, 0x00, 0xC0, 0x40,
                          0x00, 0x00, 0x00, 0x00,  0x00, 0x00, 0xC0, 0x3F });
    bytes = Join(bytes, { 0x00, 0x00, 0x00 });              // no flag, count 0
    ByteBuffer packet = Wire(bytes);

    HelpFramePlayerReport const report = ReadHelpFramePlayerReport(packet);

    CHECK(report.reported.GetRawValue() == uint64(0x0100));
    CHECK_EQ(report.type, uint32(0));
    CHECK(report.comment.empty());
    CHECK_EQ(report.location.y, 4.0f);
    CHECK_EQ(report.location.z, 5.0f);
    CHECK_EQ(report.location.x, 6.0f);
    CHECK_EQ(report.location.mapId, uint32(0));
    CHECK_EQ(report.location.facing, 1.5f);
    CHECK(report.chatLines.empty());
    CHECK(!report.hasReportedLine);
    CHECK_EQ(packet.rpos(), packet.size());
}

// 0x9E6670: the lag type (the Lua argument minus one), the map id, then the three floats.
TEST(HelpFrameReports_LagReportBytes)
{
    ByteBuffer packet = Wire({ 0x01, 0x00, 0x00, 0x00,  0x12, 0x02, 0x00, 0x00,
                               0x00, 0x00, 0x80, 0x3F,  0x00, 0x00, 0x00, 0x40,  0x00, 0x00, 0x40, 0x40 });

    HelpFrameLagReport const report = ReadHelpFrameLagReport(packet);

    CHECK_EQ(report.lagType, uint32(1));
    CHECK_EQ(report.mapId, uint32(530));
    CHECK_EQ(report.x, 1.0f);
    CHECK_EQ(report.y, 2.0f);
    CHECK_EQ(report.z, 3.0f);
    CHECK_EQ(packet.rpos(), packet.size());
}

// A packet that ends early is refused by the reader, never read past its end.
TEST(HelpFrameReports_ShortPacketsThrow)
{
    bool bugThrew = false;
    try
    {
        ByteBuffer packet = Wire({ 0x00, 0x40, 'd', 'o' });  // the text is cut short
        ReadHelpFrameTextReport(packet);
    }
    catch (ByteBufferException const&)
    {
        bugThrew = true;
    }
    CHECK(bugThrew);

    bool lagThrew = false;
    try
    {
        ByteBuffer packet = Wire({ 0x01, 0x00, 0x00, 0x00 });
        ReadHelpFrameLagReport(packet);
    }
    catch (ByteBufferException const&)
    {
        lagThrew = true;
    }
    CHECK(lagThrew);

    bool playerThrew = false;
    try
    {
        ByteBuffer packet = Wire({ 0x20, 0x00, 0x00, 0x00 });  // ends inside the position block
        ReadHelpFramePlayerReport(packet);
    }
    catch (ByteBufferException const&)
    {
        playerThrew = true;
    }
    CHECK(playerThrew);
}

// A line count above the 60 the client keeps is refused before any line is read. The packet is whole, with
// every length and time of its 61 lines, so only the cap can make the reader throw.
TEST(HelpFrameReports_TooManyChatLinesThrow)
{
    // No guid byte, no comment, type 0 (3 bytes of bits), the block, then flag 0 and count 61 in 22 bits:
    // 0 | 0000000000000000111101 | 0 = 0x00 0x00 0x7A. The 61 lengths of 13 bits (0) end 816 bits in, so 99
    // more bytes; then the 61 times (u32) with no text.
    std::vector<uint8> bytes = { 0x00, 0x00, 0x00 };
    bytes = Join(bytes, BlockOne());
    bytes = Join(bytes, { 0x00, 0x00, 0x7A });
    bytes = Join(bytes, std::vector<uint8>(99, 0x00));
    bytes = Join(bytes, std::vector<uint8>(61 * 4, 0x00));
    ByteBuffer packet = Wire(bytes);

    bool threw = false;
    try
    {
        ReadHelpFramePlayerReport(packet);
    }
    catch (ByteBufferException const&)
    {
        threw = true;
    }
    CHECK(threw);
}

// The same packet with the 60 lines the client keeps reads whole.
TEST(HelpFrameReports_SixtyChatLinesRead)
{
    // Count 60: 0 | 0000000000000000111100 | 0 = 0x00 0x00 0x78. 803 bits of flag, count and lengths, so 98 more
    // bytes after the first three; then the 60 times.
    std::vector<uint8> bytes = { 0x00, 0x00, 0x00 };
    bytes = Join(bytes, BlockOne());
    bytes = Join(bytes, { 0x00, 0x00, 0x78 });
    bytes = Join(bytes, std::vector<uint8>(98, 0x00));
    bytes = Join(bytes, std::vector<uint8>(60 * 4, 0x00));
    ByteBuffer packet = Wire(bytes);

    HelpFramePlayerReport const report = ReadHelpFramePlayerReport(packet);

    CHECK_EQ(report.chatLines.size(), size_t(60));
    CHECK_EQ(packet.rpos(), packet.size());
}
