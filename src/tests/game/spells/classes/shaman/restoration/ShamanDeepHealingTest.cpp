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

/// Tests of Deep Healing's fraction (the Restoration mastery, 77226): the engine's aura-354 loop in
/// UnitCombat::SpellHealingBonusDone reads the mastery amount with its fraction (Combat::MasteryAmount of the
/// coefficient and the player's mastery points), not the aura's integer amount, so 13.33 points at 3.0 a point heal for
/// 39.99 percent of the health missing, not 39. The loop itself needs a player in a world: scenario 1737 reads its
/// Riptide tick and its Healing Stream Totem's tick.

#include "support/TestHarness.h"
#include "combat/SpellBonus.h"
#include "spells/classes/shaman/Shaman.h"
#include "game/spells/classes/shaman/ShamanTestHelpers.h"

using namespace ShamanTests;

namespace
{
    /// Deep Healing's coefficient (77226, effect 0) and a mastery whose points carry a fraction whose three-fold crosses a
    /// whole number badly: 13.33 points are 39.99 percent.
    float const COEFFICIENT = 3.0f;
    float const POINTS = 13.33f;
}

TEST(ShamanDeepHealing_TheAmountKeepsTheFractionOfTheMasteryPoints)
{
    float const amount = Combat::MasteryAmount(COEFFICIENT, POINTS);
    CHECK(amount > 39.9899f && amount < 39.9901f);
    // the aura's integer holds 39
    CHECK_EQ(int32(amount), 39);
}

TEST(ShamanDeepHealing_AHalfEmptyTargetTakesTheFloatTermNotTheIntegerOne)
{
    float const withFraction = Shaman::DeepHealingMultiplier(COEFFICIENT, POINTS, 50, 100);
    // 1 + 0.3999 x 0.5
    CHECK(withFraction > 1.19994f && withFraction < 1.19996f);
    // the integer 39 would give 1.195
    float const withInteger = (100.0f + 39.0f * 0.5f) / 100.0f;
    CHECK(withFraction > withInteger + 0.004f);
}

TEST(ShamanDeepHealing_ACasterWithNoDeepHealingGivesTheWholeMultiplier)
{
    // The per-tick read (Combat::HealingFromHealthPctMultiplier, which Riptide's and Earthliving's ticks and every
    // direct heal call): a caster that holds no aura 354 changes nothing. The loop over a
    // player's mastery needs a player in a world: scenario 1737 reads two Riptide ticks at two healths.
    BareCreature caster;
    caster.Be(50249, 12);
    BareCreature target;
    target.Be(50249, 15);
    SpellRowStorage row;
    SpellEntry const& riptide = SpellRow(row, 61295);
    CHECK(Combat::HealingFromHealthPctMultiplier(caster, target, riptide) == 1.0f);
}
