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

/// Tests of spells/classes/shaman/enhancement/ImprovedShields.cpp: the one effect-value row it registers (Water Shield's orb,
/// 52128), in the game's table too, the orb's mana from the exact value (872 from 758.416 raised 15 percent, where the
/// engine's own cut of the base gave 871) and the row's answers for an effect that is not the orb's mana. Scenario 1705
/// records the orbs of the three ranks and the proc cooldown in play.

#include "support/TestHarness.h"
#include "spells/classes/shaman/enhancement/ImprovedShields.h"
#include "spells/hooks/EffectValueHook.h"
#include "spells/data/SpellMgr.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "game/spells/classes/shaman/ShamanTestHelpers.h"

#include <cstddef>

using namespace ShamanTests;

namespace
{
    uint32 const WATER_SHIELD = 52127;
    uint32 const WATER_SHIELD_ORB = 52128;
}

TEST(ShamanImprovedShields_TheFileHoldsItsOneRowInTheGame)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Shaman::RegisterImprovedShields(registry), uint32(1));
    CHECK_EQ(registry.Count(), std::size_t(1));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(EffectValueHook::Key), std::size_t(1));
    CHECK(registry.Find<EffectValueHook>(WATER_SHIELD_ORB) != NULL);
    // The shield itself holds no row of the file.
    CHECK(registry.Find<EffectValueHook>(WATER_SHIELD) == NULL);
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(game.Find<EffectValueHook>(WATER_SHIELD_ORB) == registry.Find<EffectValueHook>(WATER_SHIELD_ORB));
}

TEST(ShamanImprovedShields_TheOrbIsTheExactValueCutOnce)
{
    // Rank 3: 758.416 x 1.15 = 872.18, where the cut base 758 x 1.15 = 871.7 gave 871.
    CHECK_EQ(Shaman::WaterShieldOrbMana(758.416f * 1.15f, 871), int32(872));
    // Rank 1: 758.416 x 1.05 = 796.3, where 758 x 1.05 = 795.9 gave 795.
    CHECK_EQ(Shaman::WaterShieldOrbMana(758.416f * 1.05f, 795), int32(796));
    // No rank: 758.416 is 758.
    CHECK_EQ(Shaman::WaterShieldOrbMana(758.416f, 758), int32(758));
    // An exact value below one point is no value read: the engine's own stays.
    CHECK_EQ(Shaman::WaterShieldOrbMana(0.0f, 871), int32(871));
    CHECK_EQ(Shaman::WaterShieldOrbMana(0.9f, 5), int32(5));
    CHECK_EQ(Shaman::WaterShieldOrbMana(-3.0f, 5), int32(5));
}

TEST(ShamanImprovedShields_TheRowLeavesAnotherEffectAlone)
{
    SpellRowStorage storage;
    SpellEntry const& orb = SpellRow(storage, WATER_SHIELD_ORB);
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    BareCreature shaman;
    shaman.Be(50249, 61);
    int32 value = 871;
    EffectValueContext second(shaman, NULL, orb, EFFECT_INDEX_1, value);
    CHECK(game.Dispatch<EffectValueHook>(WATER_SHIELD_ORB, second).IsContinue());
    CHECK_EQ(value, int32(871));
}
