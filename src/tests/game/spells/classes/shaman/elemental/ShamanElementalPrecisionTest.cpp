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


/// Tests of the Spirit-to-hit rule (Combat::RatingFromGainedStat): an aura 220 talent of Spirit (Elemental Precision,
/// Balance of Power, Enlightened Judgements, Twisted Faith) gives its percent of the Spirit gained above the level's base,
/// not of the whole Spirit. Scenario 1685 runs it on a staged shaman.

#include "support/TestHarness.h"
#include "combat/RatingFromStat.h"

TEST(ShamanElementalPrecision_TheRatingIsThePercentOfTheSpiritAboveTheBase)
{
    // A level 85 dwarf shaman: 155 base Spirit and 100 gained; the top rank counts the 100 and not the 255.
    CHECK_EQ(Combat::RatingFromGainedStat(255.0f, 155.0f, 100), 100);
    CHECK(Combat::RatingFromGainedStat(255.0f, 155.0f, 100) != 255);
}

TEST(ShamanElementalPrecision_NothingGainedGivesNoRating)
{
    CHECK_EQ(Combat::RatingFromGainedStat(160.0f, 160.0f, 100), 0);
    CHECK_EQ(Combat::RatingFromGainedStat(0.0f, 0.0f, 33), 0);
}

TEST(ShamanElementalPrecision_ASpiritBelowTheBaseGivesNothing)
{
    // A Spirit lowered below the base gains nothing, and takes no hit rating the holder has from his gear.
    CHECK_EQ(Combat::RatingFromGainedStat(150.0f, 160.0f, 100), 0);
    CHECK_EQ(Combat::RatingFromGainedStat(150.0f, 160.0f, 50), 0);
}

TEST(ShamanElementalPrecision_EachRankTakesItsPercentOfTheGain)
{
    // Elemental Precision 33, 66 and 100 percent; Balance of Power and Enlightened Judgements 50 and 100.
    CHECK_EQ(Combat::RatingFromGainedStat(460.0f, 160.0f, 33), 99);
    CHECK_EQ(Combat::RatingFromGainedStat(460.0f, 160.0f, 66), 198);
    CHECK_EQ(Combat::RatingFromGainedStat(460.0f, 160.0f, 100), 300);
    CHECK_EQ(Combat::RatingFromGainedStat(460.0f, 160.0f, 50), 150);
}

TEST(ShamanElementalPrecision_AFractionIsCutTowardZero)
{
    CHECK_EQ(Combat::RatingFromGainedStat(261.0f, 160.0f, 33), 33);
    CHECK_EQ(Combat::RatingFromGainedStat(163.0f, 160.0f, 33), 0);
}
