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

/// Tests of spells/classes/shaman/restoration/EarthShield.cpp: the two rows it registers on Earth Shield (974), in the
/// game's table too, the spell power share of a charge, the glyph's raise, and what the aura-amount row leaves alone.
/// Scenario 1720 records the amount of a shield and the heals it casts against the shaman's own healing power.

#include "support/TestHarness.h"
#include "spells/classes/shaman/restoration/EarthShield.h"
#include "spells/hooks/AuraAmountHook.h"
#include "spells/hooks/OnProcHook.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "game/spells/classes/shaman/ShamanTestHelpers.h"

#include <cstddef>
#include <cstdint>

using namespace ShamanTests;

namespace
{
    uint32 const EARTH_SHIELD = 974;
}

TEST(ShamanEarthShield_TheFileHoldsItsTwoRowsOnEarthShieldInTheGame)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Shaman::RegisterEarthShield(registry), uint32(2));
    CHECK_EQ(registry.Count(), std::size_t(2));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(AuraAmountHook::Key), std::size_t(1));
    CHECK_EQ(registry.CountAt(OnProcHook::Key), std::size_t(1));
    CHECK(registry.Find<AuraAmountHook>(EARTH_SHIELD) != NULL);
    CHECK(registry.Find<OnProcHook>(EARTH_SHIELD) != NULL);
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(game.Find<AuraAmountHook>(EARTH_SHIELD) == registry.Find<AuraAmountHook>(EARTH_SHIELD));
    CHECK(game.Find<OnProcHook>(EARTH_SHIELD) == registry.Find<OnProcHook>(EARTH_SHIELD));
    // The heal (379) a charge casts carries no row of its own.
    CHECK(registry.Find<AuraAmountHook>(379) == NULL);
    CHECK(registry.Find<OnProcHook>(379) == NULL);
}

TEST(ShamanEarthShield_TheShareIsThePowerTimesTheCoefficientRoundedDown)
{
    struct Vector
    {
        int32 power;
        float coefficient;
        int32 share;
    };
    Vector const vectors[] =
    {
        // 0.1949 of the power, rounded down
        { 5000, 0.1949f, 974 }, { 1000, 0.1949f, 194 }, { 100, 0.1949f, 19 }, { 5, 0.1949f, 0 },
        // No power, or a negative one (a debuff): no share
        { 0, 0.1949f, 0 }, { -300, 0.1949f, 0 },
        // No coefficient: no share
        { 5000, 0.0f, 0 },
    };
    for (Vector const& v : vectors)
    {
        CHECK_EQ(Shaman::EarthShieldShare(v.power, v.coefficient), v.share);
    }
    // The theorycraft's coefficient (4.3): 0.1949 of the Nature healing power per charge
    CHECK(Shaman::EarthShieldCoefficient() == 0.1949f);
}

TEST(ShamanEarthShield_TheGlyphRaisesTheAmountByItsPercentAndNoGlyphLeavesItWhole)
{
    // With Glyph of Earth Shield (63279 effect 0: 20 percent) and without (0)
    CHECK_EQ(Shaman::EarthShieldGlyphed(5000, 20), int32(6000));
    CHECK_EQ(Shaman::EarthShieldGlyphed(5000, 0), int32(5000));
    // Rounded down
    CHECK_EQ(Shaman::EarthShieldGlyphed(1001, 20), int32(1201));
    CHECK_EQ(Shaman::EarthShieldGlyphed(3, 20), int32(3));
    // Nothing from nothing, and no overflow at the largest amount
    CHECK_EQ(Shaman::EarthShieldGlyphed(0, 20), int32(0));
    CHECK_EQ(Shaman::EarthShieldGlyphed(-10, 20), int32(0));
    CHECK_EQ(Shaman::EarthShieldGlyphed(INT32_MAX, 20), int32(INT32_MAX));
}

TEST(ShamanEarthShield_TheAmountRowLeavesACreatureCasterAndAnotherEffectAlone)
{
    SpellHandlerRegistry registry;
    Shaman::RegisterEarthShield(registry);
    BareCreature caster;
    caster.Be(50249, 4);
    BareCreature target;
    target.Be(50249, 5);
    SpellRowStorage storage;
    SpellEntry const& shield = SpellRow(storage, EARTH_SHIELD);

    // A creature caster: the base amount stays
    int32 amount = 1416;
    AuraAmountContext creature(&caster, target, shield, EFFECT_INDEX_0, amount);
    CHECK(registry.Dispatch<AuraAmountHook>(EARTH_SHIELD, creature).IsContinue());
    CHECK_EQ(amount, int32(1416));

    // No caster found: the base amount stays
    AuraAmountContext orphan(NULL, target, shield, EFFECT_INDEX_0, amount);
    CHECK(registry.Dispatch<AuraAmountHook>(EARTH_SHIELD, orphan).IsContinue());
    CHECK_EQ(amount, int32(1416));

    // The pushback effect's amount stays
    amount = 30;
    AuraAmountContext pushback(&caster, target, shield, EFFECT_INDEX_1, amount);
    CHECK(registry.Dispatch<AuraAmountHook>(EARTH_SHIELD, pushback).IsContinue());
    CHECK_EQ(amount, int32(30));
}
