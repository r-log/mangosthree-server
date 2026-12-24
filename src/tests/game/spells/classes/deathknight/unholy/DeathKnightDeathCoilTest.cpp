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

/// Tests of deathknight/unholy/DeathCoil.cpp: the rows it registers (the dummy effect of Death Coil and of its two
/// starting-zone versions, the damage's value) and the heal's factor. The casts need a unit on a map and are the harness
/// scenarios' to prove.

#include "support/TestHarness.h"
#include "support/SpellHandlerGolden.h"
#include "spells/classes/deathknight/unholy/DeathCoil.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/hooks/DummyEffectHook.h"
#include "spells/hooks/EffectValueHook.h"

#include <cstddef>
#include <utility>

TEST(DeathKnightDeathCoil_TheFileHoldsTheDummiesAndTheRelicInTheGame)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(DeathKnight::RegisterDeathCoil(registry), uint32(4));
    CHECK_EQ(registry.Count(), std::size_t(4));
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    for (uint32 spellId : { 47541u, 52375u, 59134u })
    {
        CHECK(registry.Find<DummyEffectHook>(spellId) != NULL);
        CHECK(game.Find<DummyEffectHook>(spellId) == registry.Find<DummyEffectHook>(spellId));
        CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(DummyEffectHook::Key), spellId)));
    }
    CHECK(registry.Find<EffectValueHook>(47632) != NULL);
    CHECK(game.Find<EffectValueHook>(47632) == registry.Find<EffectValueHook>(47632));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(EffectValueHook::Key), uint32(47632))));
    CHECK(registry.Find<DummyEffectHook>(47541) != registry.Find<DummyEffectHook>(52375));
}

TEST(DeathKnightDeathCoil_TheHealIsSevenHalvesOfTheDummyValue)
{
    CHECK_EQ(DeathKnight::DeathCoilHeal(1000, 7), 3500);
    CHECK_EQ(DeathKnight::DeathCoilHeal(1001, 7), 3503);
    CHECK_EQ(DeathKnight::DeathCoilHeal(460, 3), 690);
}
