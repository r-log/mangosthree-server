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

/// Tests of deathknight/blood/BloodBoil.cpp: its one effect-value row and the
/// bonus of a diseased target.

#include "support/TestHarness.h"
#include "support/SpellHandlerGolden.h"
#include "spells/classes/deathknight/blood/BloodBoil.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/hooks/EffectValueHook.h"

#include <cstddef>
#include <utility>

TEST(DeathKnightBloodBoil_TheFileHoldsItsRowsInTheGame)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(DeathKnight::RegisterBloodBoil(registry), uint32(1));
    CHECK_EQ(registry.Count(), std::size_t(1));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(EffectValueHook::Key), std::size_t(1));
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    for (uint32 spellId : { 48721u })
    {
        CHECK(registry.Find<EffectValueHook>(spellId) != NULL);
        CHECK(game.Find<EffectValueHook>(spellId) == registry.Find<EffectValueHook>(spellId));
        CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(EffectValueHook::Key), spellId)));
    }
}

TEST(DeathKnightBloodBoil_TheDiseaseBonusScalesWithTheValueAndAttackPower)
{
    CHECK_EQ(DeathKnight::BloodBoilDiseaseBonus(356, 10000.0f), int32(445));
    CHECK_EQ(DeathKnight::BloodBoilDiseaseBonus(356, 0.0f), int32(95));
    CHECK_EQ(DeathKnight::BloodBoilDiseaseBonus(0, 2000.0f), int32(70));
}
