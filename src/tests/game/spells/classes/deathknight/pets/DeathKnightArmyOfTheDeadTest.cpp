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

/// Tests of deathknight/pets/ArmyOfTheDead.cpp: the row of 42650, the damage a channelling knight takes and the AI's
/// registration. The summons and the taunt need a map: a scenario of the death knight's campaign judges them.

#include "support/TestHarness.h"
#include "support/SpellHandlerGolden.h"
#include "spells/classes/deathknight/pets/ArmyOfTheDead.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/hooks/AuraAmountHook.h"
#include "ai/CreatureAI.h"

#include <cstddef>
#include <utility>

TEST(DeathKnightArmyOfTheDead_TheFileHoldsTheChannelsAmountRow)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(DeathKnight::RegisterArmyOfTheDead(registry), uint32(1));
    CHECK_EQ(registry.Count(), std::size_t(1));
    CHECK(registry.Find<AuraAmountHook>(42650) != NULL);
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AuraAmountHook::Key), uint32(42650))));
    CHECK(CreatureAIRepository::Instance().HasItem(DeathKnight::ARMY_GHOUL_AI));
}

TEST(DeathKnightArmyOfTheDead_TheDamageTakenFallsByDodgePlusParry)
{
    CHECK_EQ(DeathKnight::ArmyDamageTaken(20.0f, 10.0f), int32(-30));
    CHECK_EQ(DeathKnight::ArmyDamageTaken(12.6f, 8.7f), int32(-21));
    CHECK_EQ(DeathKnight::ArmyDamageTaken(0.0f, 0.0f), int32(0));
    CHECK_EQ(DeathKnight::ArmyDamageTaken(80.0f, 60.0f), int32(-100));
}

TEST(DeathKnightArmyOfTheDead_NoBossIsTaunted)
{
    // A trash creature and an elite; a world boss by rank; a raid boss of rank 1 the client shows as a boss (47120's
    // flags 108); flags 72 hold no boss flag.
    CHECK(DeathKnight::ArmyMayTaunt(0, 0));
    CHECK(DeathKnight::ArmyMayTaunt(1, 72));
    CHECK(!DeathKnight::ArmyMayTaunt(3, 0));
    CHECK(!DeathKnight::ArmyMayTaunt(1, 108));
}
