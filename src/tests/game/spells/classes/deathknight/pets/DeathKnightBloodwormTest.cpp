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

/// Tests of deathknight/pets/Bloodworm.cpp: the rows of Blood Parasite and its burst, the AI's registration, what a
/// worm takes of the knight, the chance and the heal of its burst. The summon and the burst need a map: the scenarios
/// judge them.

#include "support/TestHarness.h"
#include "support/SpellHandlerGolden.h"
#include "spells/classes/deathknight/pets/Bloodworm.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/SelectTargetsHook.h"
#include "ai/CreatureAI.h"

#include <cstddef>
#include <utility>

TEST(DeathKnightBloodworm_TheFileHoldsTheRanksCheckProcRowsAndTheBurstsTargets)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(DeathKnight::RegisterBloodworm(registry), uint32(3));
    CHECK_EQ(registry.Count(), std::size_t(3));
    CHECK(registry.Find<CheckProcHook>(49027) != NULL);
    CHECK(registry.Find<CheckProcHook>(49542) != NULL);
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(CheckProcHook::Key), uint32(49027))));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(CheckProcHook::Key), uint32(49542))));
    CHECK(registry.Find<SelectTargetsHook>(81280) != NULL);
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(SelectTargetsHook::Key), uint32(81280))));
    CHECK(CreatureAIRepository::Instance().HasItem(DeathKnight::BLOODWORM_AI));
}

TEST(DeathKnightBloodworm_TheWormTakesItsShareOfTheKnight)
{
    Shared::GuardianNumbers const numbers = DeathKnight::BloodwormNumbers(100000, 3000.0f, 1400);
    CHECK_EQ(numbers.health, uint32(24500));
    CHECK_EQ(numbers.swingMs, uint32(1400));
    CHECK_EQ(numbers.weaponMin, 150.0f);
    CHECK_EQ(numbers.weaponMax, 150.0f);
    CHECK_EQ(numbers.attackPower, int32(0));
    CHECK_EQ(numbers.mana, uint32(0));
    CHECK_EQ(numbers.bonusDamage, int32(0));
}

TEST(DeathKnightBloodworm_TheBurstGrowsLikelierWithStacksAndMissingHealth)
{
    CHECK_EQ(DeathKnight::BloodwormBurstChance(3, 50.0f), 37.5f);
    CHECK_EQ(DeathKnight::BloodwormBurstChance(7, 25.0f), 43.75f);
    CHECK_EQ(DeathKnight::BloodwormBurstChance(5, 0.0f), 0.0f);
    CHECK_EQ(DeathKnight::BloodwormBurstChance(14, 80.0f), 100.0f);
}

TEST(DeathKnightBloodworm_TheBurstHealsFivePercentOfTheWormsHealthAStack)
{
    CHECK_EQ(DeathKnight::BloodwormBurstHeal(24500, 3), int32(3675));
    CHECK_EQ(DeathKnight::BloodwormBurstHeal(49025, 6), int32(14707));
}
