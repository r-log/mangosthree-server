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

/// Combat/MagicResistance.h: the 4.3.4 resistance model as pure functions. The level constants and the averages are the
/// client's own sheet; the binary chance is the fit to the retail 4.3.4 sniff (build 15595). The partial steps are the
/// era's 10% steps: from an average of 10% the steps k/10 with a share 0.5 - 2.5 x |k/10 - average| above 0, below it
/// one 10% step with chance average / 10% (the mean stays the average).

#include "support/TestHarness.h"

#include "combat/MagicResistance.h"

#include <cmath>

namespace
{
    bool Near(double a, double b, double tolerance)
    {
        return std::fabs(a - b) <= tolerance;
    }

    /// The mean step, as a share of the damage, over all 10000 rolls.
    double MeanShare(float average)
    {
        double sum = 0.0;
        for (uint32 roll = 0; roll < 10000; ++roll)
        {
            sum += double(Combat::PartialResistTenths(average, roll)) / 10.0;
        }
        return sum / 10000.0;
    }
}

TEST(MagicResistance_LevelConstantFollowsTheClientsSheet)
{
    CHECK(Near(Combat::ResistanceLevelConstant(85), 587.5, 1e-3));
    CHECK(Near(Combat::ResistanceLevelConstant(80), 400.0, 1e-3));
    CHECK(Near(Combat::ResistanceLevelConstant(83), 506.5, 1e-3));
    CHECK(Near(Combat::ResistanceLevelConstant(60), 150.0, 1e-3));
    CHECK(Near(Combat::ResistanceLevelConstant(10), 50.0, 1e-3));
}

TEST(MagicResistance_AverageIsResistanceOverResistancePlusConstantHeldAtThreeQuarters)
{
    CHECK(Near(Combat::AverageResistance(97, 85), 0.14171, 1e-5));
    CHECK(Near(Combat::AverageResistance(195, 85), 0.24920, 1e-5));
    CHECK(Near(Combat::AverageResistance(97, 80), 0.19517, 1e-5));
    CHECK(Near(Combat::AverageResistance(10000, 85), 0.75, 1e-6));
    CHECK(Near(Combat::AverageResistance(0, 85), 0.0, 1e-9));
    CHECK(Near(Combat::AverageResistance(-5, 85), 0.0, 1e-9));
}

TEST(MagicResistance_BinaryChanceIsTheFitInHundredthsOfAPercent)
{
    CHECK_EQ(Combat::BinaryResistChance(97, 85), 183);
    CHECK_EQ(Combat::BinaryResistChance(195, 85), 361);
    CHECK_EQ(Combat::BinaryResistChance(85, 85), 160);
    CHECK_EQ(Combat::BinaryResistChance(0, 85), 0);
    CHECK_EQ(Combat::BinaryResistChance(-3, 85), 0);
    // it scales with the caster's level as the level constant does: a level 80 caster's constant is 400 x 5200 / 587.5
    CHECK_EQ(Combat::BinaryResistChance(97, 80), int32(10000.0 * 97.0 / (97.0 + 400.0 * 5200.0 / 587.5)));
}

TEST(MagicResistance_PartialStepsAtAnAverageOfAbout14Percent)
{
    float const average = Combat::AverageResistance(97, 85);
    // the cumulative shares are 1457.3, 5414.5 and 8957.3 of 10000: the step changes after the roll that passes them
    CHECK_EQ(Combat::PartialResistTenths(average, 0), 0u);
    CHECK_EQ(Combat::PartialResistTenths(average, 1456), 0u);
    CHECK_EQ(Combat::PartialResistTenths(average, 1458), 1u);
    CHECK_EQ(Combat::PartialResistTenths(average, 5414), 1u);
    CHECK_EQ(Combat::PartialResistTenths(average, 5415), 2u);
    CHECK_EQ(Combat::PartialResistTenths(average, 8957), 2u);
    CHECK_EQ(Combat::PartialResistTenths(average, 8958), 3u);
    CHECK_EQ(Combat::PartialResistTenths(average, 9999), 3u);
    CHECK(Near(MeanShare(average), double(average), 0.0005));
}

TEST(MagicResistance_BelowTenPercentTheOnlyStepIsOneTenth)
{
    CHECK(Near(MeanShare(0.05f), 0.05, 0.0005));
    for (uint32 roll = 0; roll < 10000; roll += 7)
    {
        CHECK(Combat::PartialResistTenths(0.05f, roll) <= 1u);
    }
    CHECK_EQ(Combat::PartialResistTenths(0.0f, 0), 0u);
    CHECK_EQ(Combat::PartialResistTenths(0.0f, 9999), 0u);
    CHECK_EQ(Combat::PartialResistTenths(0.05f, 4999), 1u);
    CHECK_EQ(Combat::PartialResistTenths(0.05f, 5001), 0u);
}

TEST(MagicResistance_AtTheCapTheStepsAreSixToNineTenths)
{
    CHECK(Near(MeanShare(0.75f), 0.75, 0.0005));
    for (uint32 roll = 0; roll < 10000; roll += 3)
    {
        uint32 const step = Combat::PartialResistTenths(0.75f, roll);
        CHECK(step >= 6u && step <= 9u);
    }
}

TEST(MagicResistance_EffectiveResistanceSumsAndClampsAtZero)
{
    CHECK_EQ(Combat::EffectiveResistance(97, -20, 0), 77);
    CHECK_EQ(Combat::EffectiveResistance(97, 0, 120), 0);
    CHECK_EQ(Combat::EffectiveResistance(0, 0, 0), 0);
    CHECK_EQ(Combat::EffectiveResistance(100, 30, 10), 120);
}

TEST(MagicResistance_OnlyPlainDamageEffectsAreDamageOnly)
{
    CHECK(Combat::IsDamageOnlyEffect(2, 0));    // school damage
    CHECK(Combat::IsDamageOnlyEffect(0, 0));    // no effect
    CHECK(Combat::IsDamageOnlyEffect(9, 0));    // health leech
    CHECK(Combat::IsDamageOnlyEffect(6, 3));    // periodic damage
    CHECK(Combat::IsDamageOnlyEffect(6, 53));   // periodic leech
    CHECK(Combat::IsDamageOnlyEffect(129, 89)); // periodic damage percent from an enemy area aura
    CHECK(!Combat::IsDamageOnlyEffect(3, 0));   // dummy
    CHECK(!Combat::IsDamageOnlyEffect(6, 33));  // a slow
    CHECK(!Combat::IsDamageOnlyEffect(77, 0));  // script effect
    CHECK(!Combat::IsDamageOnlyEffect(64, 0));  // trigger spell
}
