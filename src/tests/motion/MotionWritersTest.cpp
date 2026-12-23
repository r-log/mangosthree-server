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

#include "support/TestHarness.h"

#include "Opcodes.h"
#include "WorldPacket.h"
#include "Change.h"
#include "PacketMatrix.h"
#include "Writers.h"
#include "movement/MonsterMovePacket.h"
#include "movement/MonsterMovePath.h"
#include "movement/MoveSpline.h"
#include "Utilities/ObjectGuid.h"
#include "movement/spline.h"
#include "wire/MonsterMoveCodec.h"
#include "wire/KnockBackCodec.h"
#include "wire/MovementCodec.h"
#include "wire/MovementFamilies.h"
#include "wire/MovementSequences.h"
#include "wire/TeleportCodec.h"
#include "Replay.hpp"

#include <cstring>
#include <fstream>
#include <string>
#include <vector>

using namespace Motion;

namespace
{
    std::string Hex(ByteBuffer const& b)
    {
        static const char* digits = "0123456789ABCDEF";
        std::string s;
        for (size_t i = 0; i < b.size(); ++i)
        {
            s += digits[b.contents()[i] >> 4];
            s += digits[b.contents()[i] & 0xF];
        }
        return s;
    }

    WorldPacket FromHex(uint16 opcode, char const* hex)
    {
        WorldPacket p(opcode, std::strlen(hex) / 2);
        for (char const* c = hex; *c; c += 2)
        {
            const int hi = (c[0] <= '9') ? c[0] - '0' : c[0] - 'A' + 10;
            const int lo = (c[1] <= '9') ? c[1] - '0' : c[1] - 'A' + 10;
            p << uint8((hi << 4) | lo);
        }
        return p;
    }

    struct GoldenPacket
    {
        uint16      opcode;
        std::string hex;      ///< the payload as the golden spells it (upper-case hex)
    };

    // Every S line of `name` whose opcode is `opcode`.
    void ServerLines(const char* name, uint16 opcode, std::vector<GoldenPacket>& out)
    {
        const std::string path = std::string(MANGOS_TEST_DATA_DIR) + "/movement/" + name;
        std::ifstream in(path.c_str());
        REQUIRE(bool(in));
        std::string text;
        while (std::getline(in, text))
        {
            loadtest::CaptureLine line;
            std::string error;
            if (!loadtest::ParseCaptureLine(text, line, error) || line.direction != 'S' || line.opcode != opcode) { continue; }
            GoldenPacket g;
            g.opcode = opcode;
            static const char* digits = "0123456789ABCDEF";
            for (size_t i = 0; i < line.bytes.size(); ++i)
            {
                g.hex += digits[line.bytes[i] >> 4];
                g.hex += digits[line.bytes[i] & 0xF];
            }
            out.push_back(g);
        }
    }

    // Decodes a registry packet whole; REQUIREs success.
    void DecodeRegistry(GoldenPacket const& g, Wire::MovementStatus& st)
    {
        WorldPacket p = FromHex(g.opcode, g.hex.c_str());
        Wire::DecodeResult res;
        REQUIRE(Wire::DecodeWhole(p, Wire::SequenceFor(g.opcode), st, res, false));
    }

    uint8 MoveTypeOf(uint16 opcode)
    {
        bool isSpline = false;
        MatrixRow const* row = RowForOpcode(opcode, &isSpline);
        return row ? uint8(SpeedIndex(row->type)) : 0xFF;
    }
}

TEST(MotionWriters_rebuild_every_speed_set_in_the_client_golden)
{
    const uint16 opcodes[] = { SMSG_MOVE_SET_RUN_SPEED, SMSG_MOVE_SET_SWIM_SPEED, SMSG_MOVE_SET_FLIGHT_SPEED };
    size_t rebuilt = 0;
    for (size_t i = 0; i < 3; ++i)
    {
        std::vector<GoldenPacket> lines;
        ServerLines("client-15595.log", opcodes[i], lines);
        for (size_t j = 0; j < lines.size(); ++j)
        {
            Wire::MovementStatus st;
            DecodeRegistry(lines[j], st);
            WorldPacket out;
            REQUIRE(BuildMover(out, st.guid, st.counter, SpeedChange(MoveTypeOf(opcodes[i]), st.value)));
            CHECK_EQ(out.GetOpcode(), opcodes[i]);
            CHECK_STR(Hex(out), lines[j].hex);
            ++rebuilt;
        }
    }
    CHECK(rebuilt >= 19);   // 9 run, 3 swim, 7 flight in the golden
}

TEST(MotionWriters_rebuild_the_flag_sets_in_the_client_golden)
{
    const uint16 opcodes[] = { SMSG_MOVE_SET_CAN_FLY, SMSG_MOVE_UNSET_CAN_FLY, SMSG_FORCE_MOVE_ROOT, SMSG_FORCE_MOVE_UNROOT };
    size_t rebuilt = 0;
    for (size_t i = 0; i < 4; ++i)
    {
        std::vector<GoldenPacket> lines;
        ServerLines("client-15595.log", opcodes[i], lines);
        bool isSpline = true;
        MatrixRow const* row = RowForOpcode(opcodes[i], &isSpline);
        REQUIRE(row != NULL && !isSpline);
        for (size_t j = 0; j < lines.size(); ++j)
        {
            Wire::MovementStatus st;
            DecodeRegistry(lines[j], st);
            WorldPacket out;
            REQUIRE(BuildMover(out, st.guid, st.counter, FlagChange(row->type, row->apply)));
            CHECK_STR(Hex(out), lines[j].hex);
            ++rebuilt;
        }
    }
    CHECK(rebuilt >= 6);   // 2 + 2 + 1 + 1
}

TEST(MotionWriters_rebuild_the_spline_packets_in_the_goldens)
{
    struct Source { const char* golden; uint16 opcode; };
    const Source sources[] =
    {
        { "peer-walk-15595.log",   SMSG_SPLINE_MOVE_SET_RUN_SPEED },
        { "peer-walk-15595.log",   SMSG_SPLINE_MOVE_SET_SWIM_SPEED },
        { "peer-walk-15595.log",   SMSG_SPLINE_MOVE_SET_FLIGHT_SPEED },
        { "client-15595.log",      SMSG_SPLINE_MOVE_SET_RUN_MODE },
        { "client-15595.log",      SMSG_SPLINE_MOVE_SET_WALK_MODE },
        { "client-15595.log",      SMSG_SPLINE_MOVE_START_SWIM },
        { "client-15595.log",      SMSG_SPLINE_MOVE_STOP_SWIM },
    };
    size_t rebuilt = 0;
    for (size_t i = 0; i < sizeof(sources) / sizeof(sources[0]); ++i)
    {
        std::vector<GoldenPacket> lines;
        ServerLines(sources[i].golden, sources[i].opcode, lines);
        bool isSpline = false;
        MatrixRow const* row = RowForOpcode(sources[i].opcode, &isSpline);
        REQUIRE(row != NULL && isSpline);
        for (size_t j = 0; j < lines.size(); ++j)
        {
            Wire::MovementStatus st;
            DecodeRegistry(lines[j], st);
            Change change = IsSpeed(row->type) ? SpeedChange(uint8(SpeedIndex(row->type)), st.value) : FlagChange(row->type, row->apply);
            WorldPacket out;
            REQUIRE(BuildSpline(out, st.guid, change));
            CHECK_STR(Hex(out), lines[j].hex);
            ++rebuilt;
        }
    }
    CHECK(rebuilt >= 240);   // 3 speeds + 50 + 50 + 69 + 68 modes and swims
}

TEST(MotionWriters_rebuild_the_teleports_and_knockbacks_in_the_families_golden)
{
    std::vector<GoldenPacket> teleports;
    ServerLines("client-15595-families.log", SMSG_MOVE_TELEPORT, teleports);
    REQUIRE(teleports.size() == 3);
    for (size_t i = 0; i < teleports.size(); ++i)
    {
        WorldPacket p = FromHex(SMSG_MOVE_TELEPORT, teleports[i].hex.c_str());
        Wire::Teleport t;
        REQUIRE(Wire::DecodeTeleport(p, t).ok());
        TeleportParams params;
        params.pos = t.pos;
        params.hasTransport = t.hasTransport;
        params.transportGuid = t.transportGuid;
        WorldPacket out;
        REQUIRE(BuildMover(out, t.guid, t.counter, TeleportChange(params)));
        CHECK_STR(Hex(out), teleports[i].hex);
    }
    std::vector<GoldenPacket> knocks;
    ServerLines("client-15595-families.log", SMSG_MOVE_KNOCK_BACK, knocks);
    REQUIRE(knocks.size() == 3);
    for (size_t i = 0; i < knocks.size(); ++i)
    {
        WorldPacket p = FromHex(SMSG_MOVE_KNOCK_BACK, knocks[i].hex.c_str());
        Wire::KnockBack k;
        REQUIRE(Wire::DecodeKnockBack(p, k).ok());
        KnockBackParams params;
        params.directionX = k.directionX;
        params.directionY = k.directionY;
        params.horizontal = k.horizontal;
        params.vertical = k.vertical;
        WorldPacket out;
        REQUIRE(BuildMover(out, k.guid, k.counter, KnockBackChange(params)));
        CHECK_STR(Hex(out), knocks[i].hex);
    }
}

TEST(MotionWriters_every_cell_round_trips_through_the_judge_and_carries_its_counter)
{
    const uint64 guid = 0x46;
    const uint32 counter = 0x1234;
    Wire::MovementStatus status;
    status.guid = 0;   // overwritten by the writer
    status.flags = 0x1;
    status.time = 0x55667788;
    status.pos.x = 1.0f; status.pos.y = 2.0f; status.pos.z = 3.0f; status.pos.o = 0.5f;

    size_t movers = 0, splines = 0, observers = 0;
    for (size_t i = 0; i < MatrixSize(); ++i)
    {
        MatrixRow const& row = MatrixRowAt(i);
        Change change;
        if (IsSpeed(row.type))                       { change = SpeedChange(uint8(SpeedIndex(row.type)), 7.5f); }
        else if (row.type == ChangeType::CollisionHeight) { change = HeightChange(2.25f, 1); }
        else if (row.type == ChangeType::KnockBack)  { KnockBackParams k; k.directionX = 0.6f; k.directionY = 0.8f; k.horizontal = 10.0f; k.vertical = -20.0f; change = KnockBackChange(k); }
        else if (row.type == ChangeType::Teleport)   { TeleportParams t; t.pos.x = 10.0f; t.pos.y = 20.0f; t.pos.z = 30.0f; t.pos.o = 1.5f; change = TeleportChange(t); }
        else                                         { change = FlagChange(row.type, row.apply); }

        WorldPacket out;
        if (row.mover)
        {
            REQUIRE(BuildMover(out, guid, counter, change));
            CHECK_EQ(out.GetOpcode(), row.mover);
            Wire::Verdict v = Wire::Judge(row.mover, out, false);
            CHECK(v.decoded);
            CHECK(v.exact);
            if (row.type == ChangeType::KnockBack)     { WorldPacket p(out); Wire::KnockBack k; REQUIRE(Wire::DecodeKnockBack(p, k).ok()); CHECK_EQ(k.counter, counter); CHECK_EQ(k.guid, guid); }
            else if (row.type == ChangeType::Teleport) { WorldPacket p(out); Wire::Teleport t; REQUIRE(Wire::DecodeTeleport(p, t).ok()); CHECK_EQ(t.counter, counter); CHECK_EQ(t.guid, guid); }
            else { Wire::MovementStatus st; Wire::DecodeResult res; REQUIRE(Wire::DecodeWhole(out, Wire::SequenceFor(row.mover), st, res, false)); CHECK_EQ(st.counter, counter); CHECK_EQ(st.guid, guid); if (IsSpeed(row.type) || row.type == ChangeType::CollisionHeight) { CHECK_EQ(st.value, change.value); } }
            ++movers;
        }
        else
        {
            CHECK(!BuildMover(out, guid, counter, change));
        }
        if (row.spline)
        {
            REQUIRE(BuildSpline(out, guid, change));
            CHECK_EQ(out.GetOpcode(), row.spline);
            Wire::Verdict v = Wire::Judge(row.spline, out, false);
            CHECK(v.decoded);
            CHECK(v.exact);
            ++splines;
        }
        else
        {
            CHECK(!BuildSpline(out, guid, change));
        }
        if (row.observer)
        {
            REQUIRE(BuildObserver(out, guid, counter, change, status));
            CHECK_EQ(out.GetOpcode(), row.observer);
            Wire::Verdict v = Wire::Judge(row.observer, out, false);
            CHECK(v.decoded);
            CHECK(v.exact);
            ++observers;
        }
        else
        {
            CHECK(!BuildObserver(out, guid, counter, change, status));
        }
    }
    CHECK_EQ(movers, size_t(26));      // 30 rows less the four server-only ones
    CHECK_EQ(splines, size_t(25));     // 30 less CanTransition x2, CollisionHeight, KnockBack, Teleport
    CHECK_EQ(observers, size_t(25));   // 26 movers less PitchRate (Task 6 fills TurnRate and Teleport; PitchRate's own reader is BLOCKED)
}

TEST(MotionWriters_the_collision_height_writer_is_the_client_layout_not_the_legacy_one)
{
    std::vector<GoldenPacket> legacy;
    ServerLines("client-15595.log", SMSG_MOVE_SET_COLLISION_HGT, legacy);
    REQUIRE(legacy.size() == 4);
    for (size_t i = 0; i < legacy.size(); ++i)
    {
        WorldPacket p = FromHex(SMSG_MOVE_SET_COLLISION_HGT, legacy[i].hex.c_str());
        CHECK(!Wire::Judge(SMSG_MOVE_SET_COLLISION_HGT, p, false).decoded);   // the pinned golden failure
    }
    WorldPacket out;
    REQUIRE(BuildMover(out, 0x46, 7, HeightChange(2.0f, 1)));
    Wire::Verdict v = Wire::Judge(SMSG_MOVE_SET_COLLISION_HGT, out, false);
    CHECK(v.decoded);
    CHECK(v.exact);
    Wire::MovementStatus st;
    Wire::DecodeResult res;
    REQUIRE(Wire::DecodeWhole(out, Wire::SequenceFor(SMSG_MOVE_SET_COLLISION_HGT), st, res, false));
    CHECK_EQ(st.value, 2.0f);
    CHECK_EQ(st.twoBits, uint8(1));
    CHECK_EQ(st.counter, 7u);
}

TEST(MotionWriters_refuse_cells_the_matrix_leaves_empty)
{
    WorldPacket out;
    CHECK(!BuildMover(out, 0x46, 0, FlagChange(ChangeType::Gait, true)));
    CHECK(!BuildSpline(out, 0x46, HeightChange(1.0f, 0)));
    CHECK(!BuildObserver(out, 0x46, 0, FlagChange(ChangeType::Swim, true), Wire::MovementStatus()));
    Change none;
    CHECK(!BuildMover(out, 0x46, 0, none));
}

// ---- the flight-back speed update, against the client's reader ----------------------------
//
// The golden strings list the bytes in the order ClientMoveUpdateFlightBackSpeed::Unpack
// (Wow-64.exe 0x14038A240) reads them, one segment per read.

namespace
{
    const uint64 kFlightBackMover = 0x4400330022110046ULL;   // guid bytes 0, 2, 3, 5 and 7 set

    Change FlightBackSpeed()
    {
        return SpeedChange(uint8(SpeedIndex(ChangeType::FlightBackSpeed)), 4.5f);
    }

    /// A mover on a transport with a vehicle id, a second time and a seat, falling with a
    /// direction, pitched and spline-elevated.
    Wire::MovementStatus FlightBackOnTransportFalling()
    {
        Wire::MovementStatus s;
        s.flags = 0x00000801;
        s.flags2 = 0x040;
        s.time = 0x000ABCDE;
        s.pos = { 1.0f, 2.0f, 3.0f, 0.5f };
        s.has.pitch = true;
        s.pitch = -0.25f;
        s.has.splineElevation = true;
        s.splineElevation = 2.5f;
        s.fall.present = true;
        s.fall.hasDirection = true;
        s.fall.time = 1200;
        s.fall.vertical = -7.5f;
        s.fall.horizontal = 7.0f;
        s.fall.cosAngle = 0.6f;
        s.fall.sinAngle = 0.8f;
        s.transport.present = true;
        s.transport.guid = 0x1F00A1B200C000EEULL;
        s.transport.pos = { 10.0f, -20.0f, 30.0f, 1.25f };
        s.transport.time = 555;
        s.transport.hasTime2 = true;
        s.transport.time2 = 556;
        s.transport.hasVehicleId = true;
        s.transport.vehicleId = 557;
        s.transport.seat = 2;
        return s;
    }

    /// Builds the observer packet for `status`, checks it against `golden`, and decodes it back.
    void CheckFlightBackUpdate(Wire::MovementStatus const& status, std::string const& golden)
    {
        WorldPacket out;
        REQUIRE(BuildObserver(out, kFlightBackMover, 0, FlightBackSpeed(), status));
        CHECK_EQ(out.GetOpcode(), uint16(SMSG_MOVE_UPDATE_FLIGHT_BACK_SPEED));
        CHECK_STR(Hex(out), golden);

        WorldPacket in = FromHex(SMSG_MOVE_UPDATE_FLIGHT_BACK_SPEED, golden.c_str());
        Wire::MovementStatus back;
        Wire::DecodeResult res;
        REQUIRE(Wire::DecodeWhole(in, Wire::SequenceFor(SMSG_MOVE_UPDATE_FLIGHT_BACK_SPEED), back, res, false));
        Wire::MovementStatus expect = status;
        expect.guid = kFlightBackMover;
        expect.value = 4.5f;
        CHECK(back == expect);
    }
}

TEST(MotionWriters_the_flight_back_speed_update_carries_a_transport_and_a_fall_as_the_client_reads)
{
    CheckFlightBackUpdate(FlightBackOnTransportFalling(), std::string(
        "00000040" "00009040" "0000803F" "00004040"                       // y, speed, x, z
        "0BDD6000010030081A"                                              // 71 bits, the spline bit first
        "9A99193F" "0000E040" "CDCC4C3F" "B0040000" "0000F0C0"            // fall: cos, horizontal, sin, time, vertical
        "00002041" "2B020000" "0000A03F" "A0" "0000F041" "2D020000"       // transport x, time, o, guid 5, z, vehicle
        "1E" "EF" "C1" "2C020000" "0000A0C1" "02" "B3"                    // transport guid 7, 0, 2, time2, y, seat, guid 4
        "0000003F" "32" "DEBC0A00" "00002040" "000080BE" "23" "10" "47" "45"));   // o, guid 5, time, elevation, pitch, guid 3, 2, 0, 7
}

TEST(MotionWriters_the_flight_back_speed_update_without_a_transport_or_a_fall_reads_no_more)
{
    Wire::MovementStatus plain;
    plain.time = 0x000ABCDE;
    plain.pos = { 1.0f, 2.0f, 3.0f, 0.5f };
    CheckFlightBackUpdate(plain, std::string(
        "00000040" "00009040" "0000803F" "00004040"                       // y, speed, x, z
        "19BB00"                                                          // 18 bits
        "0000003F" "32" "DEBC0A00" "23" "10" "47" "45"));                 // o, guid 5, time, guid 3, 2, 0, 7
}

// ---- the run-back speed set, against the client's reader ----------------------------------
//
// The golden strings list the bytes in the order ClientMoveSetRunBackSpeed::Unpack
// (Wow-64.exe 0x14036D2B0) reads them, one segment per read.

namespace
{
    /// Builds the mover packet for `guid`, checks it against `golden`, and decodes it back.
    void CheckRunBackSpeedSet(uint64 guid, std::string const& golden)
    {
        WorldPacket out;
        REQUIRE(BuildMover(out, guid, 7, SpeedChange(uint8(SpeedIndex(ChangeType::RunBackSpeed)), 4.5f)));
        CHECK_EQ(out.GetOpcode(), uint16(SMSG_MOVE_SET_RUN_BACK_SPEED));
        CHECK_STR(Hex(out), golden);

        WorldPacket in = FromHex(SMSG_MOVE_SET_RUN_BACK_SPEED, golden.c_str());
        Wire::MovementStatus back;
        Wire::DecodeResult res;
        REQUIRE(Wire::DecodeWhole(in, Wire::SequenceFor(SMSG_MOVE_SET_RUN_BACK_SPEED), back, res, false));
        CHECK_EQ(back.guid, guid);
        CHECK_EQ(back.counter, 7u);
        CHECK_EQ(back.value, 4.5f);
    }
}

TEST(MotionWriters_the_run_back_speed_set_carries_guid_byte_4_as_the_client_reads)
{
    CheckRunBackSpeedSet(0xF130001234000046ULL, std::string(
        "CB"                                                              // guid bits 0, 6, 2, 1, 3, 5, 4, 7
        "07000000" "00009040"                                             // counter, speed
        "47" "13" "F0" "35" "31"));                                       // guid 0, 4, 7, 3, 6
}

TEST(MotionWriters_the_run_back_speed_set_carries_guid_byte_5_as_the_client_reads)
{
    CheckRunBackSpeedSet(0xF1302A0000000046ULL, std::string(
        "C5" "2B"                                                         // guid bits 0, 6, 2, 1, 3, 5, 4, 7; guid 5
        "07000000" "00009040"                                             // counter, speed
        "47" "F0" "31"));                                                 // guid 0, 7, 6
}

// ---- four observer updates of a mover falling with a direction, against the client's readers ----
//
// The golden strings list the bytes in the order each client reader reads them, one segment per
// read: ClientMoveUpdateFlightSpeed::Unpack (Wow-64.exe 0x14037F910),
// ClientMoveUpdateSwimSpeed::Unpack (0x14038B940), ClientMoveUpdateSwimBackSpeed::Unpack
// (0x14037CC90) and ClientMoveUpdateCollisionHeight::Unpack (0x140390280). The fall's cosine is
// the float each reader stores at +116 of its movement status, the sine the one at +120.

namespace
{
    const uint64 kFallingMover = 0x4400330022110046ULL;   // guid bytes 0, 2, 3, 5 and 7 set

    /// A mover with no transport, falling with a direction.
    Wire::MovementStatus FallingWithDirection()
    {
        Wire::MovementStatus s;
        s.flags = 0x00000801;
        s.time = 0x000ABCDE;
        s.pos = { 1.0f, 2.0f, 3.0f, 0.5f };
        s.fall.present = true;
        s.fall.hasDirection = true;
        s.fall.time = 1200;
        s.fall.vertical = -7.5f;
        s.fall.horizontal = 7.0f;
        s.fall.cosAngle = 0.6f;
        s.fall.sinAngle = 0.8f;
        return s;
    }

    /// Builds the observer packet of `change` for the falling mover, checks it against `golden`,
    /// and decodes it back.
    void CheckFallingUpdate(uint16 opcode, Change const& change, std::string const& golden)
    {
        WorldPacket out;
        REQUIRE(BuildObserver(out, kFallingMover, 0, change, FallingWithDirection()));
        CHECK_EQ(out.GetOpcode(), opcode);
        CHECK_STR(Hex(out), golden);

        WorldPacket in = FromHex(opcode, golden.c_str());
        Wire::MovementStatus back;
        Wire::DecodeResult res;
        REQUIRE(Wire::DecodeWhole(in, Wire::SequenceFor(opcode), back, res, false));
        Wire::MovementStatus expect = FallingWithDirection();
        expect.guid = kFallingMover;
        expect.value = change.value;
        CHECK(back == expect);
    }
}

TEST(MotionWriters_the_flight_speed_update_carries_a_fall_direction_as_the_client_reads)
{
    CheckFallingUpdate(SMSG_MOVE_UPDATE_FLIGHT_SPEED, SpeedChange(uint8(SpeedIndex(ChangeType::FlightSpeed)), 8.5f),
        std::string(
        "00000040" "00000841" "0000803F" "00004040"                       // y, speed, x, z
        "100001003B8D80"                                                  // 49 bits
        "47" "32"                                                         // guid 0, 5
        "9A99193F" "0000E040" "CDCC4C3F" "0000F0C0" "B0040000"            // fall: cos, horizontal, sin, vertical, time
        "DEBC0A00" "45" "10" "0000003F" "23"));                           // time, guid 7, 2, o, guid 3
}

TEST(MotionWriters_the_swim_speed_update_carries_a_fall_direction_as_the_client_reads)
{
    CheckFallingUpdate(SMSG_MOVE_UPDATE_SWIM_SPEED, SpeedChange(uint8(SpeedIndex(ChangeType::SwimSpeed)), 4.5f),
        std::string(
        "4000020073B500"                                                  // 49 bits
        "0000803F"                                                        // x
        "9A99193F" "0000E040" "CDCC4C3F" "B0040000" "0000F0C0"            // fall: cos, horizontal, sin, time, vertical
        "45" "DEBC0A00" "00000040" "00004040" "00009040" "0000003F"       // guid 7, time, y, z, speed, o
        "10" "23" "47" "32"));                                            // guid 2, 3, 0, 5
}

TEST(MotionWriters_the_swim_back_speed_update_carries_a_fall_direction_as_the_client_reads)
{
    CheckFallingUpdate(SMSG_MOVE_UPDATE_SWIM_BACK_SPEED, SpeedChange(uint8(SpeedIndex(ChangeType::SwimBackSpeed)), 2.5f),
        std::string(
        "C9870000200580"                                                  // 49 bits
        "47" "00000040"                                                   // guid 0, y
        "CDCC4C3F" "9A99193F" "0000E040" "0000F0C0" "B0040000"            // fall: sin, cos, horizontal, vertical, time
        "10" "45" "00002040" "00004040" "23" "0000803F"                   // guid 2, 7, speed, z, guid 3, x
        "DEBC0A00" "32" "0000003F"));                                     // time, guid 5, o
}

TEST(MotionWriters_the_collision_height_update_carries_a_fall_direction_as_the_client_reads)
{
    CheckFallingUpdate(SMSG_MOVE_UPDATE_COLLISION_HEIGHT, HeightChange(2.25f, 0),
        std::string(
        "00004040" "00001040" "0000803F" "00000040"                       // z, height, x, y
        "69754000040080"                                                  // 49 bits
        "23"                                                              // guid 3
        "9A99193F" "CDCC4C3F" "0000E040" "0000F0C0" "B0040000"            // fall: cos, sin, horizontal, vertical, time
        "45" "0000003F" "47" "32" "DEBC0A00" "10"));                      // guid 7, o, guid 0, 5, time, guid 2
}

// ---- the monster move and the point-carrying stop ----------------------------------------

namespace
{
    const ObjectGuid kMover(uint64(0x0000000000010046ULL));
    const ObjectGuid kVessel(uint64(0x0000000000000102ULL));

    /// A straight spline from (1, 2, 3) to (11, 2, 3) at 5 yd/s under id 9: 2,001 ms, the 1 ms
    /// every spline starts from plus 2,000 for the 10 yd.
    void StraightSpline(Movement::MoveSpline& out)
    {
        Movement::MoveSplineInitArgs args;
        args.path.push_back(Movement::Vector3(1.0f, 2.0f, 3.0f));
        args.path.push_back(Movement::Vector3(11.0f, 2.0f, 3.0f));
        args.velocity = 5.0f;
        args.splineId = 9;
        out.Initialize(args);
    }

    /// The straight spline's bytes after the mover and the transport block: the exit byte,
    /// the start, the id, type Normal, the flags, the duration, then the linear path's point
    /// count and its destination.
    const std::string kStraightBody = std::string("00" "0000803F" "00000040" "00004040" "09000000" "00")
                                      + "00000000" "D1070000" "01000000" "00003041" "00000040" "00004040";

    /// Decodes a monster move whole and checks the straight spline's fields.
    void CheckStraightSpline(WorldPacket& p, uint16 opcode, Wire::MonsterMove& back)
    {
        p.rpos(0);
        Wire::DecodeResult r = Wire::DecodeMonsterMove(p, opcode, back);
        REQUIRE(r.ok());
        CHECK_EQ(r.consumed, p.size());
        CHECK(back.type == Wire::MonsterMoveType::Normal);
        CHECK_EQ(back.mover, kMover.GetRawValue());
        CHECK_EQ(back.id, uint32(9));
        CHECK_EQ(back.duration, uint32(2001));
        CHECK(back.path == Wire::SplinePath::Linear);
        CHECK_EQ(back.destination.x, 11.0f);
        CHECK(Wire::Judge(opcode, p, false).exact);
    }
}

TEST(MotionWriters_a_launched_spline_goes_out_as_a_monster_move)
{
    Movement::MoveSpline spline;
    StraightSpline(spline);
    WorldPacket p;
    Movement::BuildMonsterMove(p, kMover, Movement::Aboard(), spline);
    CHECK_EQ(p.GetOpcode(), uint16(SMSG_MONSTER_MOVE));
    CHECK_STR(Hex(p), "05" "4601" + kStraightBody);
    Wire::MonsterMove back;
    CheckStraightSpline(p, SMSG_MONSTER_MOVE, back);
    CHECK(!back.onTransport);
}

TEST(MotionWriters_a_spline_on_a_vehicle_seat_carries_the_vehicle_and_the_seat)
{
    Movement::MoveSpline spline;
    StraightSpline(spline);
    WorldPacket p;
    Movement::BuildMonsterMove(p, kMover, Movement::Aboard{kVessel, 2}, spline);
    CHECK_EQ(p.GetOpcode(), uint16(SMSG_MONSTER_MOVE_TRANSPORT));
    CHECK_STR(Hex(p), "05" "4601" "03" "0201" "02" + kStraightBody);
    Wire::MonsterMove back;
    CheckStraightSpline(p, SMSG_MONSTER_MOVE_TRANSPORT, back);
    CHECK(back.onTransport);
    CHECK_EQ(back.transport, kVessel.GetRawValue());
    CHECK_EQ(back.seat, int8(2));
}

TEST(MotionWriters_a_spline_on_a_deck_carries_the_vessel_and_no_seat)
{
    Movement::MoveSpline spline;
    StraightSpline(spline);
    WorldPacket p;
    Movement::BuildMonsterMove(p, kMover, Movement::Aboard{kVessel, -1}, spline);
    CHECK_EQ(p.GetOpcode(), uint16(SMSG_MONSTER_MOVE_TRANSPORT));
    CHECK_STR(Hex(p), "05" "4601" "03" "0201" "FF" + kStraightBody);
    Wire::MonsterMove back;
    CheckStraightSpline(p, SMSG_MONSTER_MOVE_TRANSPORT, back);
    CHECK(back.onTransport);
    CHECK_EQ(back.transport, kVessel.GetRawValue());
    CHECK_EQ(back.seat, int8(-1));
}

TEST(MotionWriters_the_point_carrying_stop_ends_at_the_type)
{
    // The layout the client reads: packed guid | u8 0 | float xyz | u32 splineId | u8 type =
    // Stop, and nothing after it -- a type-1 spline reads no flags word, no duration and no
    // facing. The one point is the mover's own position.
    WorldPacket p;
    Movement::BuildMonsterMoveStop(p, kMover, Movement::Aboard(), Movement::Location(1.0f, 2.0f, 3.0f, 0.0f), 6);
    CHECK_EQ(p.GetOpcode(), uint16(SMSG_MONSTER_MOVE));
    CHECK_STR(Hex(p), "05" "4601" "00" "0000803F" "00000040" "00004040" "06000000" "01");
    CHECK_EQ(p.size(), size_t(21));

    // The decoder, built from the client's own read, takes it whole: a Stop at the point given.
    Wire::MonsterMove back;
    p.rpos(0);
    REQUIRE(Wire::DecodeMonsterMove(p, SMSG_MONSTER_MOVE, back).ok());
    CHECK(back.type == Wire::MonsterMoveType::Stop);
    CHECK_EQ(back.mover, 0x0000000000010046ULL);
    CHECK_EQ(back.id, uint32(6));
    CHECK_EQ(back.exitVoluntary, uint8(0));
    CHECK_EQ(back.start.x, 1.0f);
    CHECK_EQ(back.start.y, 2.0f);
    CHECK_EQ(back.start.z, 3.0f);
    CHECK(Wire::Judge(SMSG_MONSTER_MOVE, p, false).exact);
}

TEST(MotionWriters_the_point_carrying_stop_on_a_deck_carries_the_vessel_and_no_seat)
{
    // The transport form puts the vessel and the seat between the mover and the exit byte.
    // A deck has no seat: -1.
    WorldPacket p;
    Movement::BuildMonsterMoveStop(p, kMover, Movement::Aboard{kVessel, -1}, Movement::Location(1.0f, 2.0f, 3.0f, 0.0f), 6);
    CHECK_EQ(p.GetOpcode(), uint16(SMSG_MONSTER_MOVE_TRANSPORT));
    CHECK_STR(Hex(p), "05" "4601" "03" "0201" "FF" "00" "0000803F" "00000040" "00004040" "06000000" "01");
    Wire::MonsterMove back;
    p.rpos(0);
    REQUIRE(Wire::DecodeMonsterMove(p, SMSG_MONSTER_MOVE_TRANSPORT, back).ok());
    CHECK(back.type == Wire::MonsterMoveType::Stop);
    CHECK(back.onTransport);
    CHECK_EQ(back.transport, 0x0000000000000102ULL);
    CHECK_EQ(back.seat, int8(-1));
    CHECK(Wire::Judge(SMSG_MONSTER_MOVE_TRANSPORT, p, false).exact);
}

// ---- the path body: what a smooth ground leg costs, and how far its curve strays -----------
//
// The smooth-ground-splines spec of 2026-09-22. A routed ground leg with a corner in it now
// goes out as a Catmull-Rom curve (spline flag bits 11 + 22) instead of a chain of straight
// segments, so these pin the two numbers that change: the bytes, and the distance the curve
// puts between the unit and the polyline the pathfinder drew.

namespace
{
    /// A leg's path exactly as MoveSplineInit::Launch builds it: `count` control points of
    /// which the first is the mover's own position, wrapped by SplineBase::InitCatmullRom in
    /// its two guards. `smooth` picks the interpolation mode -- and NOTHING else changes,
    /// because initializers[ModeLinear] is InitCatmullRom too (spline.cpp:66).
    void BuildLeg(Movement::Spline<int32>& out, Movement::Vector3 const* controls, uint32 count,
                  bool smooth, float facing = 0.0f)
    {
        out.init_spline(controls, count,
                        smooth ? Movement::SplineBase::ModeCatmullrom : Movement::SplineBase::ModeLinear,
                        facing);
    }

    /// The path body the writer would put on the wire for this leg.
    size_t BodySize(Movement::Spline<int32> const& spline, bool smooth)
    {
        ByteBuffer b;
        if (smooth) { Movement::WriteCatmullRomPath(spline, b); }
        else        { Movement::WriteLinearPath(spline, b); }
        return b.size();
    }

    /// The distance from `p` to the segment ab, in the horizontal plane (a footprint is
    /// horizontal; the z of a mesh route is the ground's and says nothing about clipping).
    float DistToSegment2D(Movement::Vector3 const& p, Movement::Vector3 const& a, Movement::Vector3 const& b)
    {
        const float vx = b.x - a.x, vy = b.y - a.y;
        const float wx = p.x - a.x, wy = p.y - a.y;
        const float len2 = vx * vx + vy * vy;
        float t = len2 > 0.0f ? (wx * vx + wy * vy) / len2 : 0.0f;
        if (t < 0.0f) { t = 0.0f; }
        if (t > 1.0f) { t = 1.0f; }
        const float dx = wx - t * vx, dy = wy - t * vy;
        return std::sqrt(dx * dx + dy * dy);
    }

    /// The farthest the curve ever gets from the polyline through the same control points:
    /// the whole of the corner-cutting question in one number. Sampled densely (200 steps a
    /// segment), so it is the real maximum and not a sampling artefact.
    float MaxStrayFromPolyline(Movement::Vector3 const* controls, uint32 count, float facing = 0.0f)
    {
        Movement::Spline<int32> curve;
        BuildLeg(curve, controls, count, true, facing);

        float worst = 0.0f;
        for (Movement::SplineBase::index_type i = curve.first(); i < curve.last(); ++i)
        {
            for (int step = 0; step <= 200; ++step)
            {
                Movement::Vector3 on;
                curve.evaluate_percent(i, float(step) / 200.0f, on);
                float nearest = 1e9f;
                for (uint32 k = 1; k < count; ++k)
                {
                    const float d = DistToSegment2D(on, controls[k - 1], controls[k]);
                    if (d < nearest) { nearest = d; }
                }
                if (nearest > worst) { worst = nearest; }
            }
        }
        return worst;
    }

    Movement::Vector3 V(float x, float y, float z = 0.0f) { return Movement::Vector3(x, y, z); }
}

TEST(MotionWriters_a_smooth_four_point_leg_costs_sixteen_bytes_more_than_a_linear_one)
{
    // A four-point routed leg -- the mover's own position and three points the router drew.
    // Linear: the count, the destination as a float3, and the two points between as packed
    // 11/11/10-bit offsets. Smooth: the count and three full float3 points.
    const Movement::Vector3 route[4] = { V(0, 0), V(20, 0), V(20, 20), V(40, 20) };

    Movement::Spline<int32> linear;
    Movement::Spline<int32> smooth;
    BuildLeg(linear, route, 4, false);
    BuildLeg(smooth, route, 4, true);

    // The point array is the SAME array in both modes: one leading guard, the four controls,
    // one trailing guard. SetSmooth adds no point and drops none.
    CHECK_EQ(uint32(linear.getPointCount()), uint32(smooth.getPointCount()));
    CHECK_EQ(uint32(linear.getPointCount()), uint32(6));
    CHECK_EQ(linear.getPoint(5).x, route[3].x);      // the trailing guard duplicates the last control
    CHECK_EQ(linear.getPoint(5).y, route[3].y);

    const size_t linearBytes = BodySize(linear, false);
    const size_t smoothBytes = BodySize(smooth, true);
    CHECK_EQ(linearBytes, size_t(4 + 12 + 4 + 4));   // count + destination + two packed offsets
    CHECK_EQ(smoothBytes, size_t(4 + 12 * 3));       // count + three float3 points
    CHECK_EQ(smoothBytes - linearBytes, size_t(16));

    // Both forms carry the same three points: the writer's count is pointCount - 3 either way.
    ByteBuffer lin, cat;
    Movement::WriteLinearPath(linear, lin);
    Movement::WriteCatmullRomPath(smooth, cat);
    uint32 linCount = 0, catCount = 0;
    lin >> linCount;
    cat >> catCount;
    CHECK_EQ(linCount, uint32(3));
    CHECK_EQ(catCount, uint32(3));
}

TEST(MotionWriters_a_smooth_two_point_leg_costs_nothing_and_buys_nothing)
{
    // The spec's reason for keeping two-point legs linear was "a line with more bytes". The
    // bytes are in fact IDENTICAL -- one point either way, and the linear form spends its one
    // point on the full-float destination -- so the reason is the other half: a Catmull-Rom
    // through two points IS the straight line, and switching the mode buys nothing at all.
    const Movement::Vector3 route[2] = { V(0, 0), V(30, 0) };

    Movement::Spline<int32> linear;
    Movement::Spline<int32> smooth;
    BuildLeg(linear, route, 2, false);
    BuildLeg(smooth, route, 2, true);
    CHECK_EQ(BodySize(linear, false), size_t(16));
    CHECK_EQ(BodySize(smooth, true), size_t(16));

    // And the curve is the line: nowhere does it leave it by a millimetre.
    CHECK(MaxStrayFromPolyline(route, 2) < 0.001f);
}

TEST(MotionWriters_a_smooth_leg_lands_exactly_on_its_last_point)
{
    // Arrival drift, answered on the server's own evaluator -- which is what MoveSpline reads
    // to decide the leg ended, and so what `status.arrived` is measured against. The last
    // segment's four control points are (c[n-3], c[n-2], c[n-1], guard = c[n-1]), and a
    // Catmull-Rom at t=1 returns its THIRD point: the last real one, to the float.
    const Movement::Vector3 route[4] = { V(0, 0), V(20, 0), V(20, 20), V(40, 20) };
    Movement::Spline<int32> smooth;
    BuildLeg(smooth, route, 4, true);

    Movement::Vector3 end;
    smooth.evaluate_percent(Movement::SplineBase::index_type(smooth.last() - 1), 1.0f, end);
    CHECK_EQ(end.x, route[3].x);
    CHECK_EQ(end.y, route[3].y);
    CHECK_EQ(end.z, route[3].z);

    // And it starts exactly on the mover's own position, so the leg's first frame does not
    // teleport it: the first segment's t=0 is its second control point, which Launch has
    // already overwritten with where the unit really stands.
    Movement::Vector3 begin;
    smooth.evaluate_percent(smooth.first(), 0.0f, begin);
    CHECK_EQ(begin.x, route[0].x);
    CHECK_EQ(begin.y, route[0].y);
}

TEST(MotionWriters_the_curve_strays_from_the_polyline_in_proportion_to_the_leg)
{
    // Corner cutting, measured. A Catmull-Rom INTERPOLATES every control point, so it can
    // never cut a corner off: what it does is swing wide of the segments either side of one.
    // For a right-angle corner of equal legs L the worst stray is 2L/27 -- 7.4% of a leg --
    // and it scales linearly with L. That is the whole risk, and it is a length, not a shape.
    //
    // The pathfinder smooths at SMOOTH_PATH_STEP_SIZE = 4 yd (PathFinder.h:48), so its own
    // corners are short-legged and the stray is centimetres. The NEGATIVE CHECK is the same
    // corner widened: at 60 yd a leg the curve leaves the polyline by four and a half yards,
    // which would put a unit through a wall the polyline cleared.
    struct Case { float leg; float expect; };
    const Case cases[] = { { 4.0f, 4.0f * 2.0f / 27.0f },
                           { 12.0f, 12.0f * 2.0f / 27.0f },
                           { 60.0f, 60.0f * 2.0f / 27.0f } };

    for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); ++i)
    {
        const float L = cases[i].leg;
        const Movement::Vector3 corner[3] = { V(0, 0), V(L, 0), V(L, L) };
        const float stray = MaxStrayFromPolyline(corner, 3);
        CHECK(std::fabs(stray - cases[i].expect) < 0.02f * L);
    }

    // The ceiling the harness's smooth-ground-corner scenario asserts against, stated here so
    // the two cannot drift. Writing a segment in Hermite form and subtracting the straight line
    // between its ends leaves P(t) - L(t) = h10(t)(m_in - d) + h11(t)(m_out - d), and |h10| and
    // |h11| both peak at 4/27 -- so for points a step s apart the stray can never exceed 8s/27.
    // The pathfinder smooths at SMOOTH_PATH_STEP_SIZE = 4 yd (PathFinder.h:48), which caps it at
    // 1.19 yd; the scenario's kStrayCeiling is 1.25, that with float headroom. The number is a
    // statement about the ROUTER'S STEP and not a tolerance fitted to an answer.
    const Movement::Vector3 meshCorner[3] = { V(0, 0), V(4, 0), V(4, 4) };
    CHECK(MaxStrayFromPolyline(meshCorner, 3) < 8.0f * 4.0f / 27.0f);
    CHECK(MaxStrayFromPolyline(meshCorner, 3) > 0.20f);    // and it is a real curve, not a no-op

    // The widened corner blows straight past that ceiling, because the ceiling is in the step:
    // 60 yd legs stray four and a half yards from the polyline. That is the clip, and it is why
    // the flag rides on the pathfinder's own points and nothing is allowed to widen them.
    const Movement::Vector3 wide[3] = { V(0, 0), V(60, 0), V(60, 60) };
    CHECK(MaxStrayFromPolyline(wide, 3) > 4.0f);
    CHECK(MaxStrayFromPolyline(wide, 3) < 8.0f * 60.0f / 27.0f);
}

// ---- the fall: slow and normal ----------------------------------------------------------

namespace
{
    bool FallNear(float a, float b, float tolerance)
    {
        return (a > b ? a - b : b - a) <= tolerance;
    }

    /// A fall spline from (0, 0, 15) to (7.53, 0, 11), a glide of 10 yd/s over the fall, slow when `slow`.
    void FallSpline(Movement::MoveSpline& out, bool slow)
    {
        Movement::MoveSplineInitArgs args;
        args.path.push_back(Movement::Vector3(0.0f, 0.0f, 15.0f));
        args.path.push_back(Movement::Vector3(7.53f, 0.0f, 11.0f));
        args.flags.falling = true;
        args.flags.fallingSlow = slow;
        args.splineId = 3;
        out.Initialize(args);
    }
}

TEST(MotionWriters_the_slow_fall_clock_and_curve_follow_the_slow_flag)
{
    CHECK(FallNear(Movement::computeFallTime(4.0f, true), 0.7529f, 0.001f));
    CHECK(FallNear(Movement::computeFallTime(4.0f, false), 0.6440f, 0.001f));
    CHECK(FallNear(Movement::computeFallTime(50.0f, true), 7.3243f, 0.001f));
    CHECK(FallNear(Movement::computeFallTime(50.0f, false), 2.2768f, 0.001f));
    CHECK(FallNear(Movement::computeFallTime(1.0f, true), 0.3220f, 0.001f));
    CHECK(FallNear(Movement::computeFallElevation(0.4f, true, 0.0f), 1.5300f, 0.001f));
    CHECK(FallNear(Movement::computeFallElevation(0.4f, false, 0.0f), 1.5433f, 0.001f));
    CHECK(FallNear(Movement::computeFallElevation(0.2f, true, 0.0f), 0.3858f, 0.001f));
}

TEST(MotionWriters_a_slow_fall_spline_lasts_and_sinks_by_the_slow_curve)
{
    Movement::MoveSpline slow;
    FallSpline(slow, true);
    CHECK_EQ(slow.Duration(), 752);
    slow.updateState(400);
    CHECK(FallNear(slow.ComputePosition().z, 13.47f, 0.01f));
    CHECK(FallNear(slow.ComputePosition().x, 4.00f, 0.01f));
    slow.updateState(300);
    CHECK(FallNear(slow.ComputePosition().z, 11.37f, 0.01f));

    Movement::MoveSpline normal;
    FallSpline(normal, false);
    CHECK_EQ(normal.Duration(), 643);
    normal.updateState(400);
    CHECK(FallNear(normal.ComputePosition().z, 13.457f, 0.01f));
    CHECK(FallNear(normal.ComputePosition().x, 4.68f, 0.01f));
    normal.updateState(300);
    CHECK(FallNear(normal.ComputePosition().z, 11.0f, 0.02f));
}
