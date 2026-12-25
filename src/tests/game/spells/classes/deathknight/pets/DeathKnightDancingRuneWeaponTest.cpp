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

/// Tests of deathknight/pets/DancingRuneWeapon.cpp: the AfterCast and OnProc rows of 49028 and the EffectValue row of
/// 56815, each in the game's table and the golden, the rune weapon's AI in the creature AI registry, the spells it
/// repeats and the numbers it takes.
/// The summon, the copies and the weapon's fight need a map: scenarios of the death knight's campaign judge them.

#include "support/TestHarness.h"
#include "support/SpellHandlerGolden.h"
#include "spells/classes/deathknight/pets/DancingRuneWeapon.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/hooks/AfterCastHook.h"
#include "spells/hooks/EffectValueHook.h"
#include "spells/hooks/OnProcHook.h"
#include "ai/CreatureAI.h"

#include <cstddef>
#include <utility>

TEST(DeathKnightDancingRuneWeapon_TheFileHoldsItsThreeRowsInTheGame)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(DeathKnight::RegisterDancingRuneWeapon(registry), uint32(3));
    CHECK_EQ(registry.Count(), std::size_t(3));
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(registry.Find<AfterCastHook>(49028) != NULL);
    CHECK(registry.Find<OnProcHook>(49028) != NULL);
    CHECK(game.Find<AfterCastHook>(49028) == registry.Find<AfterCastHook>(49028));
    CHECK(game.Find<OnProcHook>(49028) == registry.Find<OnProcHook>(49028));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AfterCastHook::Key), uint32(49028))));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(OnProcHook::Key), uint32(49028))));
    CHECK(registry.Find<EffectValueHook>(56815) != NULL);
    CHECK(game.Find<EffectValueHook>(56815) == registry.Find<EffectValueHook>(56815));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(EffectValueHook::Key), uint32(56815))));
}

TEST(DeathKnightDancingRuneWeapon_TheRuneWeaponsAIIsRegisteredByName)
{
    SpellHandlerRegistry registry;
    DeathKnight::RegisterDancingRuneWeapon(registry);
    CHECK_STR(DeathKnight::RUNE_WEAPON_AI, "DeathKnightRuneWeaponAI");
    CHECK(CreatureAIRepository::Instance().HasItem(DeathKnight::RUNE_WEAPON_AI));
}

TEST(DeathKnightDancingRuneWeapon_RepeatsTenSpellsAndNoOther)
{
    for (uint32 spell : { 45462, 45477, 45902, 47541, 48721, 49998, 50842, 55050, 56815, 77575 })
    {
        CHECK(DeathKnight::RuneWeaponCopies(spell));
    }
    CHECK(!DeathKnight::RuneWeaponCopies(43265));       // Death and Decay
    CHECK(!DeathKnight::RuneWeaponCopies(46584));       // Raise Dead, a summon
    CHECK(!DeathKnight::RuneWeaponCopies(47632));       // Death Coil's damage, which the weapon's own Death Coil casts
}

TEST(DeathKnightDancingRuneWeapon_TakesTheKnightsWeaponAndAttackPower)
{
    Shared::GuardianNumbers const numbers = DeathKnight::RuneWeaponNumbers(12000, 700.0f, 1100.0f, 2800, 3500);
    CHECK_EQ(numbers.health, uint32(12000));
    CHECK_EQ(numbers.mana, uint32(0));
    CHECK_EQ(numbers.weaponMin, 700.0f);
    CHECK_EQ(numbers.weaponMax, 1100.0f);
    CHECK_EQ(numbers.swingMs, uint32(3500));
    CHECK_EQ(numbers.PowerSwingMs(), uint32(3500));
    CHECK_EQ(numbers.attackPower, int32(2800));
    CHECK_EQ(numbers.bonusDamage, int32(0));
}
