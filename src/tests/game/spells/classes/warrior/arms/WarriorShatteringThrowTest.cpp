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

/// Tests of warrior/arms/ShatteringThrow.cpp: the two rows it registers, the after-cast row of the throw (64382) and the
/// dummy-effect row of its removal (64380), both in the game's table too, and the shield mechanic's mask (29, bit 28).
/// Scenario 1847 records the removal of a Divine Shield and an Ice Block.

#include "support/TestHarness.h"
#include "support/SpellHandlerGolden.h"
#include "game/spells/classes/warrior/WarriorTestHelpers.h"
#include "spells/classes/warrior/arms/ShatteringThrow.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/hooks/AfterCastHook.h"
#include "spells/hooks/DummyEffectHook.h"

#include <cstddef>
#include <utility>

TEST(WarriorShatteringThrow_TheFileHoldsAnAfterCastRowAndADummyEffectRowInTheGame)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Warrior::RegisterShatteringThrow(registry), uint32(2));
    CHECK_EQ(registry.Count(), std::size_t(2));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(AfterCastHook::Key), std::size_t(1));
    CHECK_EQ(registry.CountAt(DummyEffectHook::Key), std::size_t(1));
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(registry.Find<AfterCastHook>(Warrior::SHATTERING_THROW) != NULL);
    CHECK(registry.Find<DummyEffectHook>(Warrior::SHATTERING_THROW_REMOVAL) != NULL);
    CHECK(game.Find<AfterCastHook>(Warrior::SHATTERING_THROW) == registry.Find<AfterCastHook>(Warrior::SHATTERING_THROW));
    CHECK(game.Find<DummyEffectHook>(Warrior::SHATTERING_THROW_REMOVAL) ==
          registry.Find<DummyEffectHook>(Warrior::SHATTERING_THROW_REMOVAL));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AfterCastHook::Key), Warrior::SHATTERING_THROW)));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(DummyEffectHook::Key), Warrior::SHATTERING_THROW_REMOVAL)));
    CHECK_EQ(Warrior::SHATTERING_THROW, uint32(64382));
    CHECK_EQ(Warrior::SHATTERING_THROW_REMOVAL, uint32(64380));

    // each spell holds the row of its own hook only
    CHECK(registry.Find<DummyEffectHook>(Warrior::SHATTERING_THROW) == NULL);
    CHECK(registry.Find<AfterCastHook>(Warrior::SHATTERING_THROW_REMOVAL) == NULL);
}

TEST(WarriorShatteringThrow_TheMaskIsTheShieldMechanicsBit)
{
    CHECK_EQ(uint32(MECHANIC_IMMUNE_SHIELD), uint32(29));
    CHECK_EQ(Warrior::IMMUNE_SHIELD_MECHANIC_MASK, uint32(1) << (uint32(MECHANIC_IMMUNE_SHIELD) - 1));
    CHECK_EQ(Warrior::IMMUNE_SHIELD_MECHANIC_MASK, uint32(0x10000000));
}
