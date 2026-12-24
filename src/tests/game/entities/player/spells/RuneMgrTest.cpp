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

/// Decoupling D4k: a death knight's runes, initialised, spent, converted, readied, regenerated and
/// sent with no character.
///
/// Before this PR RuneMgr held a pointer to its owner and read the owner's class, auras and haste
/// rating and wrote the owner's regeneration fields and session. Now the reads are parameters and
/// the writes are callbacks, so every case builds a RuneMgr from nothing, and a Wire records what
/// the callbacks received, in call order: each rune fact as the packet the session's builder makes
/// of it (opcode and bytes) and each regeneration write (rune type and the float's bits).
///
/// The convert auras are opaque identities: three suitably aligned blocks of a local array stand
/// for three auras. Aura is only forward-declared here, as in the manager, so nothing in this file
/// could dereference one -- which is what the manager promises.
///
/// A fresh RuneMgr is uninitialised, as it always was (the owner calls Init() at creation, at login
/// and on `.reset level` / `.reset stats`), so every case starts with Init() for a death knight.
///
/// The expected values are derived by hand in the comments; the float goldens are IEEE single
/// precision, each operation rounded to nearest. That is what every build computes: x86-64 does
/// float arithmetic in SSE2 by default, the 32-bit builds are forced there (/arch:SSE2,
/// -msse2 -mfpmath=sse, MangosPlatform.cmake), and on AArch64, where GCC may contract a*b+c into a
/// fused multiply-add, none of these expressions has that shape.

#include "support/TestHarness.h"
#include "entities/player/spells/RuneMgr.h"
#include "data/dbc/SharedDefines.h"
#include "WorldPacket.h"
#include "session/packets/entities/RunePackets.h"

#include <cstddef>
#include <cstdio>
#include <cstring>
#include <map>
#include <string>
#include <utility>
#include <vector>

namespace
{
    // Three stand-in auras. The manager stores and compares these pointers only. Each
    // is the start of its own block aligned for any object type, so the converted pointer values
    // are well defined even though Aura's own alignment is not visible here.
    alignas(std::max_align_t) char s_auraStorage[3][sizeof(std::max_align_t)];
    Aura const* const kAuraA = reinterpret_cast<Aura const*>(&s_auraStorage[0][0]);
    Aura const* const kAuraB = reinterpret_cast<Aura const*>(&s_auraStorage[1][0]);
    Aura const* const kAuraC = reinterpret_cast<Aura const*>(&s_auraStorage[2][0]);

    uint32 Bits(float value)
    {
        uint32 bits;
        std::memcpy(&bits, &value, sizeof(bits));
        return bits;
    }

    std::string PacketText(WorldPacket const& packet)
    {
        static const char* digits = "0123456789abcdef";
        std::string text;
        uint16 opcode = packet.GetOpcode();
        for (int shift = 12; shift >= 0; shift -= 4)
        {
            text += digits[(opcode >> shift) & 0x0F];
        }
        text += ":";
        text += testing::BytesToHex(packet.contents(), packet.size());
        return text;
    }

    /// What the callbacks received, in call order.
    struct Wire
    {
        std::vector<WorldPacket> packets;
        std::vector<std::string> events;                // "4f14:0103" per packet
        std::vector<std::pair<uint32, uint32> > regen;  // (rune type, the value's bits)

        /// Records the packet the session's builder makes of each reported fact.
        template <class Fact>
        std::function<void(Fact const&)> Built(void (*build)(WorldPacket&, Fact const&))
        {
            return [this, build](Fact const& fact)
            {
                WorldPacket packet;
                build(packet, fact);
                packets.push_back(packet);
                events.push_back(PacketText(packet));
            };
        }

        RuneConvertedSink Converted()
        {
            return Built(&BuildConvertRunePacket);
        }

        RunesResyncedSink Resynced()
        {
            return Built(&BuildResyncRunesPacket);
        }

        RunePowerAddedSink PowerAdded()
        {
            return Built(&BuildAddRunePowerPacket);
        }

        RuneMgr::RegenSink Regen()
        {
            return [this](uint32 runeType, float value)
            {
                regen.push_back(std::make_pair(runeType, Bits(value)));
            };
        }

        void Clear()
        {
            packets.clear();
            events.clear();
            regen.clear();
        }
    };

    /// A death knight's runes as Init() leaves them.
    void InitDeathKnight(RuneMgr& runes)
    {
        Wire ignored;
        runes.Init(CLASS_DEATH_KNIGHT, ignored.Regen());
    }

    // IEEE single-precision bit patterns used below.
    const uint32 kBits0_1 = 0x3DCCCCCD;      // 0.1f = 1000 / 10000

    /// Every slot spent with `left` ms of a 10 s recharge left.
    void SpendAll(RuneMgr& runes, uint16 left)
    {
        for (uint8 i = 0; i < MAX_RUNES; ++i)
        {
            runes.SetBaseRuneCooldown(i, RUNE_BASE_COOLDOWN);
            runes.SetRuneCooldown(i, left);
        }
    }
}

TEST(RuneMgr_InitBuildsTheSixDeathKnightRunes)
{
    RuneMgr runes;
    Wire wire;
    runes.Init(CLASS_DEATH_KNIGHT, wire.Regen());

    // runeSlotTypes: two blood, two unholy, two frost.
    const RuneType expected[MAX_RUNES] = { RUNE_BLOOD, RUNE_BLOOD, RUNE_UNHOLY, RUNE_UNHOLY, RUNE_FROST, RUNE_FROST };
    for (uint8 i = 0; i < MAX_RUNES; ++i)
    {
        CHECK_EQ(int(runes.GetBaseRune(i)), int(expected[i]));
        CHECK_EQ(int(runes.GetCurrentRune(i)), int(expected[i]));
        CHECK_EQ(int(runes.GetRuneCooldown(i)), 0);
        CHECK_EQ(int(runes.GetBaseRuneCooldown(i)), 0);
        CHECK(runes.GetRuneConvertAura(i) == NULL);
    }
    // Every slot usable: bits 0-5.
    CHECK_EQ(int(runes.GetRunesState()), 0x3F);

    // The four regeneration rates, in rune-type order, each 0.1f; no packet.
    REQUIRE(wire.regen.size() == NUM_RUNE_TYPES);
    for (uint32 i = 0; i < NUM_RUNE_TYPES; ++i)
    {
        CHECK_EQ(wire.regen[i].first, i);
        CHECK_EQ(wire.regen[i].second, kBits0_1);
    }
    CHECK(wire.events.empty());
}

TEST(RuneMgr_InitLeavesAnyOtherClassUntouched)
{
    RuneMgr runes;
    InitDeathKnight(runes);

    // A state Init() would reset.
    runes.SetBaseRuneCooldown(2, 10000);
    runes.SetRuneCooldown(2, 5000);
    runes.SetCurrentRune(1, RUNE_DEATH);
    runes.SetRuneConvertAura(1, kAuraA);

    const uint8 others[] = { CLASS_WARRIOR, CLASS_PALADIN, CLASS_HUNTER, CLASS_ROGUE, CLASS_PRIEST,
                             CLASS_SHAMAN, CLASS_MAGE, CLASS_WARLOCK, CLASS_DRUID, 0 };
    for (size_t c = 0; c < sizeof(others) / sizeof(others[0]); ++c)
    {
        Wire wire;
        runes.Init(others[c], wire.Regen());
        CHECK(wire.regen.empty());
        CHECK(wire.events.empty());
        CHECK_EQ(int(runes.GetRuneCooldown(2)), 5000);
        CHECK_EQ(int(runes.GetBaseRuneCooldown(2)), 10000);
        CHECK_EQ(int(runes.GetCurrentRune(1)), int(RUNE_DEATH));
        CHECK(runes.GetRuneConvertAura(1) == kAuraA);
        CHECK_EQ(int(runes.GetRunesState()), 0x3B);    // slot 2 on cooldown
    }

    // A death knight again: everything back to the Init() state.
    Wire wire;
    runes.Init(CLASS_DEATH_KNIGHT, wire.Regen());
    CHECK_EQ(int(runes.GetRuneCooldown(2)), 0);
    CHECK_EQ(int(runes.GetBaseRuneCooldown(2)), 0);
    CHECK_EQ(int(runes.GetCurrentRune(1)), int(RUNE_BLOOD));
    CHECK(runes.GetRuneConvertAura(1) == NULL);
    CHECK_EQ(int(runes.GetRunesState()), 0x3F);
    CHECK_EQ(int(wire.regen.size()), int(NUM_RUNE_TYPES));
}

TEST(RuneMgr_TheStateMaskFollowsSetRuneCooldown)
{
    RuneMgr runes;
    InitDeathKnight(runes);

    // A non-zero cooldown clears the slot's bit, zero sets it again.
    runes.SetRuneCooldown(2, 5000);
    CHECK_EQ(int(runes.GetRunesState()), 0x3B);        // 0x3F & ~0x04
    runes.SetRuneCooldown(5, 1);
    CHECK_EQ(int(runes.GetRunesState()), 0x1B);        // & ~0x20
    runes.SetRuneCooldown(2, 0);
    CHECK_EQ(int(runes.GetRunesState()), 0x1F);        // | 0x04
    runes.SetRuneCooldown(5, 0);
    CHECK_EQ(int(runes.GetRunesState()), 0x3F);
    CHECK_EQ(int(runes.GetRuneCooldown(2)), 0);

    // The base cooldown and the rune types do not touch the mask.
    runes.SetBaseRuneCooldown(0, 10000);
    runes.SetCurrentRune(0, RUNE_DEATH);
    runes.SetBaseRune(0, RUNE_FROST);
    CHECK_EQ(int(runes.GetRunesState()), 0x3F);
    CHECK_EQ(int(runes.GetBaseRune(0)), int(RUNE_FROST));
}

TEST(RuneMgr_AHasteAuraAndASlowOfTheSameSizeCancel)
{
    CHECK_EQ(int(RuneMgr::HasteFactor(0) * 1000.0f + 0.5f), 1000);
    CHECK_EQ(int(RuneMgr::HasteFactor(30) * 1000.0f + 0.5f), 1300);
    CHECK_EQ(int(RuneMgr::HasteFactor(-20) * 1000.0f + 0.5f), 833);
    CHECK_EQ(int(RuneMgr::HasteFactor(-50) * 1000.0f + 0.5f), 667);
    CHECK_EQ(int(RuneMgr::HasteFactor(-100) * 1000.0f + 0.5f), 500);
    CHECK_EQ(int(RuneMgr::HasteFactor(50) * RuneMgr::HasteFactor(-50) * 1000.0f + 0.5f), 1000);
}

TEST(RuneMgr_CooldownFractionEdges)
{
    RuneMgr runes;
    InitDeathKnight(runes);

    // No cooldown: 255, whatever the base.
    runes.SetBaseRuneCooldown(0, 10000);
    runes.SetRuneCooldown(0, 0);
    CHECK_EQ(int(runes.GetRuneCooldownFraction(0)), 255);

    // Zero base: 255, whatever the cooldown.
    runes.SetBaseRuneCooldown(0, 0);
    runes.SetRuneCooldown(0, 1000);
    CHECK_EQ(int(runes.GetRuneCooldownFraction(0)), 255);

    // Cooldown equal to the base (just spent): 0.
    runes.SetBaseRuneCooldown(0, 10000);
    runes.SetRuneCooldown(0, 10000);
    CHECK_EQ(int(runes.GetRuneCooldownFraction(0)), 0);

    // Partial: uint8(float(base - cd) / base * 255), truncated.
    struct Row
    {
        uint16 base;
        uint16 cd;
        int expected;
    };
    const Row rows[] =
    {
        { 10000, 2500, 191 },   // 7500/10000 = 0.75 exactly; * 255 = 191.25 -> 191
        { 10000, 5000, 127 },   // 0.5; 127.5 -> 127
        { 10000, 7500, 63 },    // 0.25; 63.75 -> 63
        { 1500, 500, 170 },     // 1000/1500 = 0.6666667f; * 255 = 170.0000051 rounds to 170.0f -> 170
        { 1500, 1000, 85 },     // 500/1500 = 0.33333334f; * 255 = 85.0000025 rounds to 85.0f -> 85
        { 10000, 1, 254 },      // 0.9999f; 254.9745 -> 254
        { 10000, 9999, 0 },     // 0.0001f; 0.0255 -> 0: a rune 1 ms into its cooldown reads as just spent
    };
    for (size_t r = 0; r < sizeof(rows) / sizeof(rows[0]); ++r)
    {
        runes.SetBaseRuneCooldown(3, rows[r].base);
        runes.SetRuneCooldown(3, rows[r].cd);
        CHECK_EQ(int(runes.GetRuneCooldownFraction(3)), rows[r].expected);
    }
}

TEST(RuneMgr_ConvertRuneSetsTheCurrentTypeAndSendsItsPacket)
{
    RuneMgr runes;
    InitDeathKnight(runes);
    Wire wire;

    runes.ConvertRune(1, RUNE_DEATH, wire.Converted());
    CHECK_EQ(int(runes.GetCurrentRune(1)), int(RUNE_DEATH));
    CHECK_EQ(int(runes.GetBaseRune(1)), int(RUNE_BLOOD));
    CHECK(runes.GetRuneConvertAura(1) == NULL);             // ConvertRune alone stores no aura

    runes.ConvertRune(4, RUNE_FROST, wire.Converted());          // already frost: still a packet
    REQUIRE(wire.packets.size() == 2);
    // uint8 index, uint8 new type.
    CHECK(wire.packets[0].GetOpcode() == SMSG_CONVERT_RUNE);
    CHECK_HEX(wire.packets[0].contents(), wire.packets[0].size(), "0103");
    CHECK(wire.packets[1].GetOpcode() == SMSG_CONVERT_RUNE);
    CHECK_HEX(wire.packets[1].contents(), wire.packets[1].size(), "0402");
}

TEST(RuneMgr_RemoveRunesByAuraEffectRestoresEverySlotOfThatAura)
{
    RuneMgr runes;
    InitDeathKnight(runes);
    Wire wire;

    // A converted slots 1 and 4, B converted slot 2.
    runes.SetRuneConvertAura(1, kAuraA);
    runes.ConvertRune(1, RUNE_DEATH, wire.Converted());
    runes.SetRuneConvertAura(4, kAuraA);
    runes.ConvertRune(4, RUNE_DEATH, wire.Converted());
    runes.SetRuneConvertAura(2, kAuraB);
    runes.ConvertRune(2, RUNE_DEATH, wire.Converted());
    wire.Clear();

    // A: slot 1 back to blood, then slot 4 back to frost, in slot order; both forget A.
    runes.RemoveRunesByAuraEffect(kAuraA, wire.Converted());
    REQUIRE(wire.events.size() == 2);
    CHECK_STR(wire.events[0], "4f14:0100");
    CHECK_STR(wire.events[1], "4f14:0402");
    CHECK_EQ(int(runes.GetCurrentRune(1)), int(RUNE_BLOOD));
    CHECK_EQ(int(runes.GetCurrentRune(4)), int(RUNE_FROST));
    CHECK(runes.GetRuneConvertAura(1) == NULL);
    CHECK(runes.GetRuneConvertAura(4) == NULL);
    CHECK_EQ(int(runes.GetCurrentRune(2)), int(RUNE_DEATH));
    CHECK(runes.GetRuneConvertAura(2) == kAuraB);

    // An aura no slot holds: nothing.
    wire.Clear();
    runes.RemoveRunesByAuraEffect(kAuraC, wire.Converted());
    CHECK(wire.events.empty());

    // KEPT: NULL matches every slot WITHOUT a convert aura -- 0, 1, 3, 4, 5 -- and restores each
    // to its base type with a packet; slot 2 keeps B.
    runes.RemoveRunesByAuraEffect(NULL, wire.Converted());
    REQUIRE(wire.events.size() == 5);
    CHECK_STR(wire.events[0], "4f14:0000");
    CHECK_STR(wire.events[1], "4f14:0100");
    CHECK_STR(wire.events[2], "4f14:0301");
    CHECK_STR(wire.events[3], "4f14:0402");
    CHECK_STR(wire.events[4], "4f14:0502");
    CHECK(runes.GetRuneConvertAura(2) == kAuraB);
}

TEST(RuneMgr_RechargeOneRuneThenBothOfAPair)
{
    RuneMgr runes;
    InitDeathKnight(runes);

    // One spent rune: 10 s at speed 1, rounded up while any of it is left.
    runes.SetBaseRuneCooldown(4, RUNE_BASE_COOLDOWN);
    runes.SetRuneCooldown(4, RUNE_BASE_COOLDOWN);
    CHECK_EQ(int(runes.Recharge(4000, 1.0f)), 0);
    CHECK_EQ(int(runes.GetRuneCooldown(4)), 6000);
    CHECK_EQ(int(runes.Recharge(5999, 1.0f)), 0);
    CHECK_EQ(int(runes.GetRuneCooldown(4)), 1);
    CHECK_EQ(int(runes.GetRunesState()), 0x2F);
    CHECK_EQ(int(runes.Recharge(1, 1.0f)), 0x10);
    CHECK_EQ(int(runes.GetRuneCooldown(4)), 0);
    CHECK_EQ(int(runes.GetRunesState()), 0x3F);

    // Ready runes: nothing moves.
    CHECK_EQ(int(runes.Recharge(5000, 1.0f)), 0);
    CHECK_EQ(int(runes.GetRunesState()), 0x3F);

    // Both of a pair: the one with less left recharges and the other waits, every pair at once.
    SpendAll(runes, 10000);
    runes.SetRuneCooldown(5, 3000);
    CHECK_EQ(int(runes.Recharge(1000, 1.0f)), 0);
    CHECK_EQ(int(runes.GetRuneCooldown(0)), 9000);     // a tie: the lower slot
    CHECK_EQ(int(runes.GetRuneCooldown(1)), 10000);
    CHECK_EQ(int(runes.GetRuneCooldown(4)), 10000);
    CHECK_EQ(int(runes.GetRuneCooldown(5)), 2000);
}

TEST(RuneMgr_RechargeOverflowsIntoTheOtherRune)
{
    RuneMgr runes;
    InitDeathKnight(runes);
    SpendAll(runes, 10000);
    runes.SetRuneCooldown(4, 1000);

    // 3000 ms: 1000 finish slot 4, the other 2000 go into slot 5.
    CHECK_EQ(int(runes.Recharge(3000, 1.0f)), 0x10);
    CHECK_EQ(int(runes.GetRuneCooldown(4)), 0);
    CHECK_EQ(int(runes.GetRuneCooldown(5)), 8000);

    // More than both need: both ready, the rest is lost.
    CHECK_EQ(int(runes.Recharge(60000, 1.0f)), 0x2F);
    CHECK_EQ(int(runes.GetRunesState()), 0x3F);
}

TEST(RuneMgr_RechargeSpeedInSmallStepsAsInOne)
{
    RuneMgr stepped;
    RuneMgr whole;
    InitDeathKnight(stepped);
    InitDeathKnight(whole);
    SpendAll(stepped, 10000);
    SpendAll(whole, 10000);

    for (int i = 0; i < 100; ++i)
    {
        stepped.Recharge(50, 1.15f);
    }
    whole.Recharge(5000, 1.15f);

    // 5000 ms at 1.15 recharge 5750 ms.
    CHECK_EQ(int(whole.GetRuneCooldown(0)), 4250);
    CHECK(stepped.GetRuneCooldown(0) >= 4249 && stepped.GetRuneCooldown(0) <= 4251);
    CHECK_EQ(int(stepped.GetRuneCooldown(1)), 10000);
}

TEST(RuneMgr_QueuedSlotIsTheSpentRuneThatWaits)
{
    RuneMgr runes;
    InitDeathKnight(runes);
    for (uint8 pair = 0; pair < 3; ++pair)
    {
        CHECK_EQ(int(runes.QueuedSlot(pair)), -1);
    }

    runes.SetRuneCooldown(4, 5000);
    CHECK_EQ(int(runes.QueuedSlot(2)), -1);            // one spent: none waits

    runes.SetRuneCooldown(5, 10000);
    CHECK_EQ(int(runes.QueuedSlot(2)), 5);
    runes.SetRuneCooldown(5, 1000);
    CHECK_EQ(int(runes.QueuedSlot(2)), 4);

    runes.SetRuneCooldown(2, 10000);
    runes.SetRuneCooldown(3, 10000);
    CHECK_EQ(int(runes.QueuedSlot(1)), 3);             // a tie: the lower slot recharges
}

TEST(RuneMgr_SetSpeedWritesTheFourFieldsOnce)
{
    RuneMgr runes;
    InitDeathKnight(runes);
    Wire wire;

    runes.SetSpeed(1.0f, wire.Regen());                 // Init left speed 1
    CHECK(wire.regen.empty());

    runes.SetSpeed(1.3f, wire.Regen());
    REQUIRE(wire.regen.size() == NUM_RUNE_TYPES);
    for (uint32 i = 0; i < NUM_RUNE_TYPES; ++i)
    {
        CHECK_EQ(wire.regen[i].first, i);
        CHECK_EQ(wire.regen[i].second, Bits(0.1f * 1.3f));
    }

    wire.Clear();
    runes.SetSpeed(1.3f, wire.Regen());
    CHECK(wire.regen.empty());

    runes.SetSpeed(1.0f, wire.Regen());
    REQUIRE(wire.regen.size() == NUM_RUNE_TYPES);
    CHECK_EQ(wire.regen[0].second, kBits0_1);

    // Init sets the speed back to 1.
    runes.SetSpeed(1.3f, wire.Regen());
    InitDeathKnight(runes);
    wire.Clear();
    runes.SetSpeed(1.0f, wire.Regen());
    CHECK(wire.regen.empty());
}

TEST(RuneMgr_SendAllTellsAnEnteringClientWhatDiffersFromSixReadyBaseRunes)
{
    RuneMgr runes;
    InitDeathKnight(runes);
    Wire wire;

    runes.SendAll(wire.Resynced(), wire.Converted());
    CHECK(wire.events.empty());

    // All ready, two slots converted: two conversions, no resync.
    runes.ConvertRune(1, RUNE_DEATH, wire.Converted());
    runes.ConvertRune(4, RUNE_DEATH, wire.Converted());
    wire.Clear();
    runes.SendAll(wire.Resynced(), wire.Converted());
    REQUIRE(wire.events.size() == 2);
    CHECK_STR(wire.events[0], "4f14:0103");
    CHECK_STR(wire.events[1], "4f14:0403");

    // A spent rune: the resync carries the base types, then the conversions follow.
    runes.SetBaseRuneCooldown(4, RUNE_BASE_COOLDOWN);
    runes.SetRuneCooldown(4, 5000);
    wire.Clear();
    runes.SendAll(wire.Resynced(), wire.Converted());
    REQUIRE(wire.packets.size() == 3);
    CHECK(wire.packets[0].GetOpcode() == SMSG_RESYNC_RUNES);
    CHECK_HEX(wire.packets[0].contents(), wire.packets[0].size(), "06000000" "00ff" "00ff" "01ff" "01ff" "027f" "02ff");
    CHECK_STR(wire.events[1], "4f14:0103");
    CHECK_STR(wire.events[2], "4f14:0403");
}

TEST(RuneMgr_ResyncAndAddRunePowerBytes)
{
    RuneMgr runes;
    InitDeathKnight(runes);
    Wire wire;

    // slot 0: base 10000, cd 2500 -> 191 (0xbf); slot 1: ready -> 255;
    // slot 2: cd == base -> 0; slot 3: death rune, base 10000, cd 5000 -> 127 (0x7f);
    // slot 4: zero base, cd 1000 -> 255; slot 5: ready -> 255.
    runes.SetBaseRuneCooldown(0, 10000);
    runes.SetRuneCooldown(0, 2500);
    runes.SetBaseRuneCooldown(2, 10000);
    runes.SetRuneCooldown(2, 10000);
    runes.SetCurrentRune(3, RUNE_DEATH);
    runes.SetBaseRuneCooldown(3, 10000);
    runes.SetRuneCooldown(3, 5000);
    runes.SetRuneCooldown(4, 1000);

    runes.ResyncRunes(wire.Resynced());
    REQUIRE(wire.packets.size() == 1);
    CHECK(wire.packets[0].GetOpcode() == SMSG_RESYNC_RUNES);
    // uint32 MAX_RUNES, then (uint8 base type, uint8 cooldown fraction) per slot.
    CHECK_HEX(wire.packets[0].contents(), wire.packets[0].size(), "06000000" "00bf" "00ff" "0100" "017f" "02ff" "02ff");

    // uint32 mask 1 << index.
    runes.AddRunePower(0, wire.PowerAdded());
    runes.AddRunePower(3, wire.PowerAdded());
    runes.AddRunePower(5, wire.PowerAdded());
    REQUIRE(wire.packets.size() == 4);
    CHECK(wire.packets[1].GetOpcode() == SMSG_ADD_RUNE_POWER);
    CHECK_HEX(wire.packets[1].contents(), wire.packets[1].size(), "01000000");
    CHECK(wire.packets[2].GetOpcode() == SMSG_ADD_RUNE_POWER);
    CHECK_HEX(wire.packets[2].contents(), wire.packets[2].size(), "08000000");
    CHECK(wire.packets[3].GetOpcode() == SMSG_ADD_RUNE_POWER);
    CHECK_HEX(wire.packets[3].contents(), wire.packets[3].size(), "20000000");

    // Neither packet changes the state.
    CHECK_EQ(int(runes.GetRuneCooldown(0)), 2500);
    CHECK_EQ(int(runes.GetRunesState()), 0x22);    // slots 1 and 5 ready
}

namespace
{
    RuneCost Cost(int32 blood, int32 unholy, int32 frost)
    {
        RuneCost cost;
        cost.of[RUNE_BLOOD] = blood;
        cost.of[RUNE_UNHOLY] = unholy;
        cost.of[RUNE_FROST] = frost;
        return cost;
    }
}

TEST(RuneMgr_PayTakesOwnRunesThenDeathRunes)
{
    RuneMgr runes;
    InitDeathKnight(runes);
    Wire wire;

    // Own type, in slot order.
    CHECK(runes.CanPay(Cost(1, 1, 1)));
    CHECK_EQ(int(runes.Pay(Cost(1, 0, 0), wire.Converted())), 0x01);
    CHECK_EQ(int(runes.SpentSlots()), 0x01);
    CHECK_EQ(int(runes.GetRuneCooldown(0)), int(RUNE_BASE_COOLDOWN));
    CHECK_EQ(int(runes.GetBaseRuneCooldown(0)), int(RUNE_BASE_COOLDOWN));
    CHECK(wire.events.empty());

    // Mixed: slot 2 turns death and pays the second blood rune; it is unholy again once spent. Own frost runes go
    // before any death rune.
    runes.SetCurrentRune(2, RUNE_DEATH);
    CHECK_EQ(int(runes.Pay(Cost(2, 0, 1), wire.Converted())), 0x16);
    REQUIRE(wire.events.size() == 1);
    CHECK_STR(wire.events[0], "4f14:0201");
    CHECK_EQ(int(runes.GetCurrentRune(2)), int(RUNE_UNHOLY));

    // Short: no blood rune is ready and there is no death rune.
    CHECK(!runes.CanPay(Cost(1, 0, 0)));
    CHECK(runes.CanPay(Cost(0, 1, 1)));
    CHECK(!runes.CanPay(Cost(0, 2, 0)));
    CHECK(runes.CanPay(Cost(-10, 0, 0)));

    runes.ClearSpentSlots();
    CHECK_EQ(int(runes.SpentSlots()), 0);
}

TEST(RuneMgr_AnOwnedDeathRuneKeepsItsTypeWhenSpent)
{
    RuneMgr runes;
    InitDeathKnight(runes);
    Wire wire;

    runes.SetCurrentRune(0, RUNE_DEATH);
    runes.SetRuneConvertAura(0, kAuraA);
    CHECK_EQ(int(runes.Pay(Cost(0, 0, 3), wire.Converted())), 0x31);
    CHECK(wire.events.empty());
    CHECK_EQ(int(runes.GetCurrentRune(0)), int(RUNE_DEATH));
    CHECK(runes.GetRuneConvertAura(0) == kAuraA);
}

TEST(RuneMgr_ConvertForTakesUnownedSlotsOfTheType)
{
    RuneMgr runes;
    InitDeathKnight(runes);
    Wire wire;
    runes.SetBaseRuneCooldown(1, RUNE_BASE_COOLDOWN);
    runes.SetRuneCooldown(1, RUNE_BASE_COOLDOWN);

    // Two, ready or not; then one more finds none.
    CHECK_EQ(int(runes.ConvertFor(kAuraA, RUNE_BLOOD, RUNE_DEATH, 2, wire.Converted())), 0x03);
    CHECK_EQ(int(runes.ConvertFor(kAuraB, RUNE_BLOOD, RUNE_DEATH, 1, wire.Converted())), 0);
    REQUIRE(wire.events.size() == 2);
    CHECK_STR(wire.events[0], "4f14:0003");
    CHECK_STR(wire.events[1], "4f14:0103");
    CHECK(runes.GetRuneConvertAura(0) == kAuraA);
    CHECK(runes.GetRuneConvertAura(1) == kAuraA);
}

TEST(RuneMgr_ReadyForConversionIsTheSlotConvertForTakes)
{
    RuneMgr runes;
    InitDeathKnight(runes);
    Wire wire;

    // All ready: nothing to ready.
    CHECK_EQ(int(runes.ReadyForConversion(RUNE_BLOOD)), 0);

    // Only slot 1 spent: it is readied and then converted, not slot 0.
    runes.SetBaseRuneCooldown(1, RUNE_BASE_COOLDOWN);
    runes.SetRuneCooldown(1, 6000);
    CHECK_EQ(int(runes.ReadyForConversion(RUNE_BLOOD)), 0x02);
    CHECK_EQ(int(runes.GetRuneCooldown(1)), 0);
    CHECK_EQ(int(runes.ConvertFor(kAuraA, RUNE_BLOOD, RUNE_DEATH, 1, wire.Converted())), 0x02);

    // The lowest slot no aura owns comes first; with every slot owned, the lowest spent one is still readied.
    SpendAll(runes, 5000);
    CHECK_EQ(int(runes.ReadyForConversion(RUNE_BLOOD)), 0x01);
    CHECK_EQ(int(runes.ConvertFor(kAuraB, RUNE_BLOOD, RUNE_DEATH, 1, wire.Converted())), 0x01);
    SpendAll(runes, 5000);
    CHECK_EQ(int(runes.ReadyForConversion(RUNE_BLOOD)), 0x01);
    CHECK_EQ(int(runes.ConvertFor(kAuraC, RUNE_BLOOD, RUNE_DEATH, 1, wire.Converted())), 0);
}

TEST(RuneMgr_ReadyRunesByCurrentType)
{
    RuneMgr runes;
    InitDeathKnight(runes);
    SpendAll(runes, 5000);
    runes.SetCurrentRune(5, RUNE_DEATH);

    // A count of 0 readies nothing; a ready rune is skipped without using up the count; then none is left.
    CHECK_EQ(int(runes.ReadyRunes(RUNE_BLOOD, 0)), 0);
    CHECK_EQ(int(runes.ReadyRunes(RUNE_BLOOD, 1)), 0x01);
    CHECK_EQ(int(runes.ReadyRunes(RUNE_BLOOD, 1)), 0x02);
    CHECK_EQ(int(runes.ReadyRunes(RUNE_BLOOD, 1)), 0);
    CHECK_EQ(int(runes.ReadyRunes(RUNE_FROST, 2)), 0x10);
    CHECK_EQ(int(runes.ReadyRunes(RUNE_DEATH, 6)), 0x20);
    CHECK_EQ(int(runes.GetRunesState()), 0x33);
}

TEST(RuneMgr_AnAuraTakesTheFreedSlotWhenTheOtherGoes)
{
    // A is Blood Tap (one slot); B and C are the two effects of Blood of the North (two slots and one).
    RuneMgr runes;
    InitDeathKnight(runes);
    Wire wire;

    // Blood Tap first: Blood of the North gets the other slot only.
    CHECK_EQ(int(runes.ConvertFor(kAuraA, RUNE_BLOOD, RUNE_DEATH, 1, wire.Converted())), 0x01);
    CHECK_EQ(int(runes.ConvertFor(kAuraB, RUNE_BLOOD, RUNE_DEATH, 2, wire.Converted())), 0x02);
    CHECK_EQ(int(runes.ConvertFor(kAuraC, RUNE_BLOOD, RUNE_DEATH, 1, wire.Converted())), 0);

    // Blood Tap ends and the held auras are offered the runes again: B has one and takes one more, no third.
    runes.RemoveRunesByAuraEffect(kAuraA, wire.Converted());
    CHECK_EQ(int(runes.ConvertFor(kAuraB, RUNE_BLOOD, RUNE_DEATH, 2, wire.Converted())), 0x01);
    CHECK_EQ(int(runes.ConvertFor(kAuraB, RUNE_BLOOD, RUNE_DEATH, 2, wire.Converted())), 0);
    CHECK_EQ(int(runes.ConvertFor(kAuraC, RUNE_BLOOD, RUNE_DEATH, 1, wire.Converted())), 0);
    CHECK(runes.GetRuneConvertAura(0) == kAuraB);
    CHECK(runes.GetRuneConvertAura(1) == kAuraB);
}

TEST(RuneMgr_BloodTapKeepsItsSlotWhenBloodOfTheNorthGoes)
{
    RuneMgr runes;
    InitDeathKnight(runes);
    Wire wire;
    runes.ConvertFor(kAuraA, RUNE_BLOOD, RUNE_DEATH, 1, wire.Converted());
    runes.ConvertFor(kAuraB, RUNE_BLOOD, RUNE_DEATH, 2, wire.Converted());

    // Blood of the North goes first: its second effect holds the slot for a moment, then loses it too.
    runes.RemoveRunesByAuraEffect(kAuraB, wire.Converted());
    CHECK_EQ(int(runes.ConvertFor(kAuraA, RUNE_BLOOD, RUNE_DEATH, 1, wire.Converted())), 0);
    CHECK_EQ(int(runes.ConvertFor(kAuraC, RUNE_BLOOD, RUNE_DEATH, 1, wire.Converted())), 0x02);
    runes.RemoveRunesByAuraEffect(kAuraC, wire.Converted());
    CHECK_EQ(int(runes.ConvertFor(kAuraA, RUNE_BLOOD, RUNE_DEATH, 1, wire.Converted())), 0);
    CHECK_EQ(int(runes.GetCurrentRune(0)), int(RUNE_DEATH));
    CHECK_EQ(int(runes.GetCurrentRune(1)), int(RUNE_BLOOD));

    runes.RemoveRunesByAuraEffect(kAuraA, wire.Converted());
    CHECK_EQ(int(runes.GetCurrentRune(0)), int(RUNE_BLOOD));
}

TEST(RuneMgr_LoginBloodTapThenBloodOfTheNorthThenTapExpires)
{
    // A login restores the saved Blood Tap before the passive talent: Init, A, then B and C.
    RuneMgr runes;
    InitDeathKnight(runes);
    Wire wire;
    runes.ConvertFor(kAuraA, RUNE_BLOOD, RUNE_DEATH, 1, wire.Converted());
    runes.ConvertFor(kAuraB, RUNE_BLOOD, RUNE_DEATH, 2, wire.Converted());
    runes.ConvertFor(kAuraC, RUNE_BLOOD, RUNE_DEATH, 1, wire.Converted());
    wire.Clear();

    runes.RemoveRunesByAuraEffect(kAuraA, wire.Converted());
    runes.ConvertFor(kAuraB, RUNE_BLOOD, RUNE_DEATH, 2, wire.Converted());
    runes.ConvertFor(kAuraC, RUNE_BLOOD, RUNE_DEATH, 1, wire.Converted());
    REQUIRE(wire.events.size() == 2);
    CHECK_STR(wire.events[0], "4f14:0000");
    CHECK_STR(wire.events[1], "4f14:0003");
    CHECK_EQ(int(runes.GetCurrentRune(0)), int(RUNE_DEATH));
    CHECK_EQ(int(runes.GetCurrentRune(1)), int(RUNE_DEATH));
}

TEST(RuneMgr_ConversionPrefersARuneThatIsNotDeathAlready)
{
    RuneMgr runes;
    InitDeathKnight(runes);
    Wire wire;
    runes.SetCurrentRune(0, RUNE_DEATH);

    // Both ready: the blood rune, not the death rune.
    CHECK_EQ(int(runes.ConvertFor(kAuraA, RUNE_BLOOD, RUNE_DEATH, 1, wire.Converted())), 0x02);

    // Both spent: the same slot is readied and then taken.
    runes.RemoveRunesByAuraEffect(kAuraA, wire.Converted());
    SpendAll(runes, 5000);
    CHECK_EQ(int(runes.ReadyForConversion(RUNE_BLOOD)), 0x02);
    CHECK_EQ(int(runes.ConvertFor(kAuraB, RUNE_BLOOD, RUNE_DEATH, 1, wire.Converted())), 0x02);
}

TEST(RuneMgr_ConvertSlotsTurnsSpentUnownedRunesOfTheTypes)
{
    RuneMgr runes;
    InitDeathKnight(runes);
    Wire wire;
    runes.Pay(Cost(1, 2, 1), wire.Converted());     // slots 0, 2, 3, 4
    runes.SetRuneConvertAura(3, kAuraA);

    // Frost and unholy only: not the blood slot, not the owned one, not the ready slot 5.
    uint32 const types = (1u << RUNE_UNHOLY) | (1u << RUNE_FROST);
    CHECK_EQ(int(runes.ConvertSlots(uint8(runes.SpentSlots() | 0x20), types, wire.Converted())), 0x14);
    REQUIRE(wire.events.size() == 2);
    CHECK_STR(wire.events[0], "4f14:0203");
    CHECK_STR(wire.events[1], "4f14:0403");
}

TEST(RuneMgr_ConvertSlotsTakesASpentRuneFromAnAuraThatRunsOutOnly)
{
    RuneMgr runes;
    InitDeathKnight(runes);
    Wire wire;

    // Slot 0 owned by an aura that runs out, slot 1 by one that does not; both spent.
    runes.ConvertFor(kAuraA, RUNE_BLOOD, RUNE_DEATH, 1, wire.Converted(), false);
    runes.ConvertFor(kAuraB, RUNE_BLOOD, RUNE_DEATH, 1, wire.Converted(), true);
    runes.SetRuneCooldown(0, 10000);
    runes.SetRuneCooldown(1, 10000);
    size_t const sent = wire.packets.size();

    CHECK_EQ(int(runes.ConvertSlots(0x03, 1u << RUNE_BLOOD, wire.Converted())), 0);
    CHECK(runes.GetRuneConvertAura(0) == NULL);
    CHECK(runes.GetRuneConvertAura(1) == kAuraB);
    CHECK_EQ(int(runes.GetCurrentRune(0)), int(RUNE_DEATH));
    CHECK_EQ(wire.packets.size(), sent);                    // it was a death rune already

    // The aura's end gives back nothing it no longer holds.
    runes.RemoveRunesByAuraEffect(kAuraA, wire.Converted());
    CHECK_EQ(int(runes.GetCurrentRune(0)), int(RUNE_DEATH));
}
