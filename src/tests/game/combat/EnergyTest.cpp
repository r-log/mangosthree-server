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

#include "combat/Energy.h"

#include <cmath>

static bool Near(float value, float expected)
{
    return std::fabs(value - expected) < 0.0001f;
}

TEST(Energy_ATickWithoutHasteGivesTwenty)
{
    float carry = 0.0f;
    CHECK_EQ(Combat::EnergyGained(Combat::ENERGY_PER_SECOND, 2000, carry), 20u);
    CHECK(carry == 0.0f);
}

TEST(Energy_TheFractionIsCarriedToTheNextTick)
{
    float carry = 0.0f;
    CHECK_EQ(Combat::EnergyGained(10.7f, 2000, carry), 21u);
    CHECK_EQ(Combat::EnergyGained(10.7f, 2000, carry), 21u);
    CHECK_EQ(Combat::EnergyGained(10.7f, 2000, carry), 22u);
}

TEST(Energy_SplitPaymentsAddUpToTheWholeTick)
{
    float carry = 0.0f;
    uint32 const atCast = Combat::EnergyGained(Combat::ENERGY_PER_SECOND, 400, carry);
    CHECK_EQ(atCast, 4u);
    CHECK_EQ(atCast + Combat::EnergyGained(Combat::ENERGY_PER_SECOND, 1600, carry), 20u);

    carry = 0.0f;
    uint32 split = 0;
    for (uint32 ms : { 137u, 263u, 450u, 1150u })
    {
        split += Combat::EnergyGained(13.0f, ms, carry);
    }
    CHECK_EQ(split, 26u);
}

TEST(Energy_AnAvoidedAbilityCostsAFifth)
{
    CHECK_EQ(Combat::EnergySpentOnAvoidedCost(40), 8u);
    CHECK_EQ(Combat::EnergySpentOnAvoidedCost(35), 7u);
    CHECK_EQ(Combat::EnergySpentOnAvoidedCost(30), 6u);
    CHECK_EQ(Combat::EnergySpentOnAvoidedCost(0), 0u);
}

TEST(Energy_TheAurasAddUpInTheModifier)
{
    CHECK(Near(Combat::EnergyRegenModifier(1.0f, 0), 0.0f));
    CHECK(Near(Combat::EnergyRegenModifier(1.0f, 25), 2.5f));
    CHECK(Near(Combat::EnergyRegenModifier(1.0f, 25 + 100), 12.5f));
    CHECK(Near(Combat::EnergyRegenModifier(1.0f, 25 - 30), -0.5f));
    CHECK(Near(Combat::EnergyRegenModifier(2.0f, 25), 15.0f));
}

TEST(Energy_TheModifierNeverGoesBelowNoEnergy)
{
    CHECK(Near(Combat::EnergyRegenModifier(1.0f, -100 + 25), -7.5f));
    CHECK(Near(Combat::EnergyRegenModifier(1.0f, -100), -Combat::ENERGY_PER_SECOND));
    CHECK(Near(Combat::EnergyRegenModifier(1.0f, -200), -Combat::ENERGY_PER_SECOND));
    CHECK(Near(Combat::EnergyRegenModifier(2.0f, -200), -Combat::ENERGY_PER_SECOND));
}

/// The ticks in `ms` milliseconds of updates of `step` each, the timer restarted as Player::Update does.
static uint32 TicksOf(uint32 ms, uint32 step)
{
    uint32 const full = 2000;
    uint32 timer = full;
    uint32 ticks = 0;
    for (uint32 at = step; at <= ms; at += step)
    {
        uint32 late = 0;
        if (Combat::RegenTimerRanOut(timer, step, late))
        {
            ++ticks;
            timer = full - (late < full ? late : full - 1);
        }
    }
    return ticks;
}

TEST(Energy_ATickDoesNotSlipByWhatAnUpdateOvershoots)
{
    CHECK_EQ(TicksOf(20000, 100), 10u);
    // 154 updates of 130 ms are 20 020 ms
    CHECK_EQ(TicksOf(20020, 130), 10u);
    CHECK_EQ(TicksOf(20000, 2500), 8u);
}

TEST(Energy_TheTimerSaysHowFarAnUpdateWentPastIt)
{
    uint32 late = 0;
    uint32 timer = 100;
    CHECK(!Combat::RegenTimerRanOut(timer, 60, late));
    CHECK_EQ(timer, 40u);
    CHECK_EQ(late, 0u);
    CHECK(Combat::RegenTimerRanOut(timer, 130, late));
    CHECK_EQ(timer, 0u);
    CHECK_EQ(late, 90u);
    CHECK(!Combat::RegenTimerRanOut(timer, 130, late));
    CHECK_EQ(timer, 0u);
    CHECK_EQ(late, 0u);
}

TEST(Energy_AnImmuneTargetFailsAnAbilityToo)
{
    for (SpellMissInfo failed : { SPELL_MISS_MISS, SPELL_MISS_DODGE, SPELL_MISS_PARRY, SPELL_MISS_IMMUNE,
                                  SPELL_MISS_IMMUNE2 })
    {
        CHECK(Combat::EnergyAbilityFailed(failed));
    }
    for (SpellMissInfo paid : { SPELL_MISS_NONE, SPELL_MISS_RESIST, SPELL_MISS_DEFLECT, SPELL_MISS_REFLECT,
                                SPELL_MISS_EVADE, SPELL_MISS_BLOCK })
    {
        CHECK(!Combat::EnergyAbilityFailed(paid));
    }
}
