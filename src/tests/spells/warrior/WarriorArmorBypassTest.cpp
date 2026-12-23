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

/// Tests of combat/ArmorReduction's armor-bypass leaves (Colossus Smash's aura 345): the percent the sum of the
/// attacker's auras gives (held between 0 and 100) and the holders' own cut (only Colossus Smash is halved against a player: patch 4.1.0), and
/// the armor that is left of a victim's after it. Scenario 1846 records the engine's use of them on a Camel and on a
/// player.

#include "support/TestHarness.h"
#include "combat/ArmorReduction.h"

TEST(WarriorArmorBypass_ThePercentIsTheSumHeldToAHundred)
{
    CHECK_EQ(Combat::ArmorBypassPercent(0), int32(0));
    CHECK_EQ(Combat::ArmorBypassPercent(100), int32(100));
    // two holders sum, and the sum stops at 100
    CHECK_EQ(Combat::ArmorBypassPercent(60), int32(60));
    CHECK_EQ(Combat::ArmorBypassPercent(200), int32(100));
    // a negative sum takes nothing
    CHECK_EQ(Combat::ArmorBypassPercent(-30), int32(0));
}

TEST(WarriorArmorBypass_OnlyColossusSmashIsHalvedAgainstAPlayer)
{
    // Colossus Smash 86346 and 108126: all of a creature's armor, half of a player's ("Bypasses less armor on players")
    CHECK_EQ(Combat::ArmorBypassHolderAmount(86346, 100, false), int32(100));
    CHECK_EQ(Combat::ArmorBypassHolderAmount(86346, 100, true), int32(50));
    CHECK_EQ(Combat::ArmorBypassHolderAmount(108126, 100, false), int32(100));
    CHECK_EQ(Combat::ArmorBypassHolderAmount(108126, 100, true), int32(50));
    // Find Weakness 91021 keeps its full 35 and 70 against a player
    CHECK_EQ(Combat::ArmorBypassHolderAmount(91021, 35, false), int32(35));
    CHECK_EQ(Combat::ArmorBypassHolderAmount(91021, 35, true), int32(35));
    CHECK_EQ(Combat::ArmorBypassHolderAmount(91021, 70, true), int32(70));
    // the half of an odd amount is cut off
    CHECK_EQ(Combat::ArmorBypassHolderAmount(86346, 25, true), int32(12));
    CHECK(Combat::HalvesBypassAgainstPlayers(86346));
    CHECK(Combat::HalvesBypassAgainstPlayers(108126));
    CHECK(!Combat::HalvesBypassAgainstPlayers(91021));
    CHECK_EQ(Combat::PLAYER_ARMOR_BYPASS_SHARE, int32(50));
    // a Smash and a Find Weakness sum after the cut: 50 + 70 against a player is held to 100
    CHECK_EQ(Combat::ArmorBypassPercent(Combat::ArmorBypassHolderAmount(86346, 100, true) +
                                        Combat::ArmorBypassHolderAmount(91021, 70, true)), int32(100));
}

TEST(WarriorArmorBypass_TheArmorLeftIsWhatThePercentDoesNotTake)
{
    // 0 takes nothing
    CHECK_EQ(Combat::ArmorAfterBypass(11000, 0), uint32(11000));
    // 100 takes all of it
    CHECK_EQ(Combat::ArmorAfterBypass(11000, 100), uint32(0));
    // a player's half
    CHECK_EQ(Combat::ArmorAfterBypass(11000, 50), uint32(5500));
    // the part taken is cut down: a quarter of 1001 is 250, so 751 are left
    CHECK_EQ(Combat::ArmorAfterBypass(1001, 25), uint32(751));
    // out of range answers as the nearest end
    CHECK_EQ(Combat::ArmorAfterBypass(11000, -5), uint32(11000));
    CHECK_EQ(Combat::ArmorAfterBypass(11000, 250), uint32(0));
    // no armor stays none, and a large armor does not overflow the product
    CHECK_EQ(Combat::ArmorAfterBypass(0, 100), uint32(0));
    CHECK_EQ(Combat::ArmorAfterBypass(4000000000u, 50), uint32(2000000000u));
}
