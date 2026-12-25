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

/// The amount a damage percent (aura 79) is read with (Aura::ExactAmountOf): a mastery's value with its fraction while
/// it stands for the aura's whole amount. The coefficients are the 4.3.4 DBC's for the five masteries of this aura:
/// Essence of the Viper 76658, Fiery Apocalypse 77220, Enhanced Elements 77223, Frozen Heart 77514, Dreadblade 77515.

#include <cmath>

#include "support/TestHarness.h"
#include "combat/SpellBonus.h"
#include "spells/auras/SpellAuras.h"

namespace
{
    float Exact(int32 amount, float modifierValue)
    {
        return Aura::ExactAmountOf(SPELL_AURA_MOD_DAMAGE_PERCENT_DONE, amount, modifierValue);
    }
}

TEST(ExactDamageAmount_AMasteryKeepsItsFraction)
{
    CHECK(Exact(17, 17.94f) == 17.94f);
    CHECK(Exact(10, 10.8f) == 10.8f);
    CHECK(Exact(20, 20.0f) == 20.0f);
}

TEST(ExactDamageAmount_AnAmountWrittenSinceIsReadAsItStands)
{
    CHECK(Exact(25, 17.94f) == 25.0f);
    CHECK(Exact(0, 17.94f) == 0.0f);
}

TEST(ExactDamageAmount_AnotherAuraTypeReadsItsAmount)
{
    CHECK(Aura::ExactAmountOf(SPELL_AURA_ADD_PCT_MODIFIER, 17, 17.94f) == 17.0f);
    CHECK(Aura::ExactAmountOf(SPELL_AURA_MOD_DAMAGE_DONE, 17, 17.94f) == 17.0f);
}

TEST(ExactDamageAmount_ANegativeValueKeepsItsFraction)
{
    CHECK(Exact(-2, -2.5f) == -2.5f);
    CHECK(Exact(-3, -2.5f) == -3.0f);
}

/// An aura is put on and taken off with the same amount and value: UpdateMasteryAuras takes it off before it writes the
/// new value. So both sides read one number, and the client's percent field loses what it got.
TEST(ExactDamageAmount_PuttingOnAndTakingOffSeeOneNumber)
{
    bool same = true;
    for (float coefficient : { 1.0f, 1.35f, 2.0f, 2.5f })
    {
        for (int hundredths = 800; hundredths <= 4000; ++hundredths)
        {
            float const value = Combat::MasteryAmount(coefficient, float(hundredths) / 100.0f);
            int32 const shown = int32(value);
            float const on = Exact(shown, value);
            float const off = Exact(shown, value);
            same = same && on == value && off == on;
            same = same && std::fabs((1.0f + on / 100.0f) - off / 100.0f - 1.0f) < 1e-6f;
        }
    }
    CHECK(same);
}
