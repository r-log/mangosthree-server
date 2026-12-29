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

/// The amount a damage percent (aura 79, or 276 by mechanic) is read with (Aura::ExactAmountOf): a mastery's value with
/// its fraction while it stands for the aura's whole amount. The coefficients are the 4.3.4 DBC's for the five
/// masteries of aura 79:
/// Essence of the Viper 76658, Fiery Apocalypse 77220, Enhanced Elements 77223, Frozen Heart 77514, Dreadblade 77515.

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

TEST(ExactDamageAmount_AMasteryByMechanicKeepsItsFractionToo)
{
    // Razor Claws 77493, 3.125 a point at 8 points and a rating's share
    CHECK(Aura::ExactAmountOf(SPELL_AURA_MOD_DAMAGE_DONE_BY_MECHANIC, 26, 26.743f) == 26.743f);
    CHECK(Aura::ExactAmountOf(SPELL_AURA_MOD_DAMAGE_DONE_BY_MECHANIC, 8, 26.743f) == 8.0f);
}

TEST(ExactDamageAmount_OnlyTheTwoDamagePercentsKeepAMasterysFraction)
{
    CHECK(Aura::KeepsMasteryFraction(SPELL_AURA_MOD_DAMAGE_PERCENT_DONE));
    CHECK(Aura::KeepsMasteryFraction(SPELL_AURA_MOD_DAMAGE_DONE_BY_MECHANIC));
    // Mana Adept, Critical Block, and the dummies of Frostburn and Elemental Overload
    CHECK(Aura::KeepsMasteryFraction(SPELL_AURA_MOD_DAMAGE_DONE_FROM_PCT_POWER));
    CHECK(Aura::KeepsMasteryFraction(SPELL_AURA_MOD_BLOCK_CRIT_CHANCE));
    CHECK(Aura::KeepsMasteryFraction(SPELL_AURA_DUMMY));
    CHECK(!Aura::KeepsMasteryFraction(SPELL_AURA_MOD_MECHANIC_DAMAGE_TAKEN_PERCENT));
    CHECK(!Aura::KeepsMasteryFraction(SPELL_AURA_ADD_PCT_MODIFIER));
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

/// The value with its fraction survives the whole amount the aura shows, for every coefficient and point.
TEST(ExactDamageAmount_EveryCoefficientAndPointKeepsItsValue)
{
    bool kept = true;
    for (float coefficient : { 1.0f, 1.35f, 2.0f, 2.5f })
    {
        for (int hundredths = 800; hundredths <= 4000; ++hundredths)
        {
            float const value = Combat::MasteryAmount(coefficient, float(hundredths) / 100.0f);
            kept = kept && Exact(int32(value), value) == value;
        }
    }
    CHECK(kept);
}
