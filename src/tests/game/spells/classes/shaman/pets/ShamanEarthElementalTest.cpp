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

/// Tests of spells/classes/shaman/enhancement/SummonEarthElemental.cpp and spells/classes/shaman/pets/EarthElemental.cpp:
/// the after-cast row of Earth Elemental Totem (2062), in the game's table too; the AI the file registers by name and the
/// permit it answers the selector; the Earth Elemental's numbers from a given owner; its leave rule (the totem of the earth
/// slot is another entry, or none) and the decision that starts Angered Earth with its cadence. The AIs themselves need a
/// world (a Pet, its owner, a map): scenario 1631 records the summon, the numbers read back from the guardian, Angered
/// Earth at its first attack and the Camel's victim the elemental.

#include "support/TestHarness.h"
#include "ai/CreatureAI.h"
#include "spells/classes/shaman/enhancement/SummonEarthElemental.h"
#include "spells/classes/shaman/pets/EarthElemental.h"
#include "spells/hooks/AfterCastHook.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "game/spells/classes/shaman/ShamanTestHelpers.h"

#include <cmath>
#include <cstddef>

using namespace ShamanTests;

namespace
{
    uint32 const FIRE_ELEMENTAL_TOTEM = 2894;
    uint32 const EARTH_ELEMENTAL_TOTEM = 2062;
    uint32 const SUMMON_FIRE_ELEMENTAL = 32982;
    uint32 const SUMMON_EARTH_ELEMENTAL = 33663;
}

TEST(ShamanEarthElemental_TheTotemSpellHoldsOneAfterCastRowInTheGame)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Shaman::RegisterSummonEarthElemental(registry), uint32(1));
    CHECK_EQ(registry.Count(), std::size_t(1));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(AfterCastHook::Key), std::size_t(1));
    CHECK(registry.Find<AfterCastHook>(EARTH_ELEMENTAL_TOTEM) != NULL);

    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(game.Find<AfterCastHook>(EARTH_ELEMENTAL_TOTEM) == registry.Find<AfterCastHook>(EARTH_ELEMENTAL_TOTEM));

    // The summon (33663), the Fire Elemental Totem's spell and its summon are no row of the file.
    for (uint32 spellId : { SUMMON_EARTH_ELEMENTAL, FIRE_ELEMENTAL_TOTEM, SUMMON_FIRE_ELEMENTAL })
    {
        CHECK(registry.Find<AfterCastHook>(spellId) == NULL);
    }
    CHECK_EQ(Shaman::EARTH_ELEMENTAL_TOTEM_SPELL, EARTH_ELEMENTAL_TOTEM);
    CHECK_EQ(Shaman::SUMMON_EARTH_ELEMENTAL_SPELL, SUMMON_EARTH_ELEMENTAL);

    // Both elementals' rows are in the game's table, each its own.
    CHECK(game.Find<AfterCastHook>(FIRE_ELEMENTAL_TOTEM) != NULL);
    CHECK(game.Find<AfterCastHook>(EARTH_ELEMENTAL_TOTEM) != NULL);
}

TEST(ShamanEarthElemental_TheFileRegistersItsAIByTheNameTheWorldGivesTheCreature)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Shaman::RegisterEarthElemental(registry), uint32(0));
    CHECK_EQ(registry.Count(), std::size_t(0));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));

    CreatureAIRegistry& ais = CreatureAIRepository::Instance();
    CHECK(ais.HasItem("EarthElementalAI"));
    CHECK_STR(Shaman::EARTH_ELEMENTAL_AI, "EarthElementalAI");

    // A second registration adds no AI again.
    std::size_t const known = ais.GetRegisteredItems().size();
    SpellHandlerRegistry again;
    CHECK_EQ(Shaman::RegisterEarthElemental(again), uint32(0));
    CHECK_EQ(ais.GetRegisteredItems().size(), known);
}

TEST(ShamanEarthElemental_TheAIFitsAPetOfItsEntryAndNoOtherCreature)
{
    uint32 const earth = Shaman::EARTH_ELEMENTAL_ENTRY;
    uint32 const fire = 15438;
    CHECK_EQ(Shaman::AssistGuardianPermit(true, earth, earth), int(PERMIT_BASE_SPECIAL));
    CHECK_EQ(Shaman::AssistGuardianPermit(false, earth, earth), int(PERMIT_BASE_NO));
    CHECK_EQ(Shaman::AssistGuardianPermit(true, fire, earth), int(PERMIT_BASE_NO));
    CHECK_EQ(Shaman::AssistGuardianPermit(true, earth, fire), int(PERMIT_BASE_NO));
    CHECK_EQ(earth, uint32(15352));
    CHECK_EQ(Shaman::EARTH_ELEMENTAL_TOTEM_ENTRY, uint32(15430));
}

TEST(ShamanEarthElemental_TheNumbersAreTheOwnersSnapshotThroughTheRulings)
{
    // An owner of 1,000 stamina and 3,000 spell power: health 8,000 + 13.75 x 1,000, the weapon 370 to 409 at 2.0 s, his
    // spell power as its attack power, no bonus damage, and the mana it was made with.
    Shaman::GuardianNumbers const numbers = Shaman::EarthElementalNumbers(1000, 3000);
    CHECK_EQ(numbers.health, uint32(21750));
    CHECK_EQ(numbers.mana, uint32(0));
    CHECK_EQ(numbers.weaponMin, 370.0f);
    CHECK_EQ(numbers.weaponMax, 409.0f);
    CHECK_EQ(numbers.swingMs, uint32(2000));
    CHECK_EQ(numbers.bonusDamage, int32(0));
    CHECK_EQ(numbers.attackPower, int32(3000));

    // The next points of stamina are 13.75 health each (truncated); the attack power is the spell power one for one.
    CHECK_EQ(Shaman::EarthElementalNumbers(1001, 3000).health, uint32(21763));
    CHECK_EQ(Shaman::EarthElementalNumbers(1002, 3000).health, uint32(21777));
    CHECK_EQ(Shaman::EarthElementalNumbers(1003, 3000).health, uint32(21791));
    CHECK_EQ(Shaman::EarthElementalNumbers(1004, 3000).health, uint32(21805));
    CHECK_EQ(Shaman::EarthElementalNumbers(1000, 3001).attackPower, int32(3001));
    CHECK_EQ(Shaman::EarthElementalNumbers(0, 0).weaponMin, 370.0f);

    // The swing of the Earth Elemental: its weapon and 3,000 / 14 x 2.0 of attack power.
    float const swing = Shaman::SwingDamage(numbers.weaponMin, numbers.attackPower, numbers.swingMs);
    CHECK(std::fabs(swing - (370.0f + 3000.0f / 14.0f * 2.0f)) < 0.001f);
    CHECK(std::fabs(swing - 798.5714f) < 0.001f);

    // An owner with nothing: the base alone; a negative stamina or spell power counts as none.
    Shaman::GuardianNumbers const bare = Shaman::EarthElementalNumbers(0, 0);
    CHECK_EQ(bare.health, uint32(8000));
    CHECK_EQ(bare.attackPower, int32(0));
    Shaman::GuardianNumbers const negative = Shaman::EarthElementalNumbers(-7, -300);
    CHECK_EQ(negative.health, uint32(8000));
    CHECK_EQ(negative.attackPower, int32(0));
}

TEST(ShamanEarthElemental_TheElementalLeavesWithItsOwnTotemOfTheEarthSlot)
{
    uint32 const own = Shaman::EARTH_ELEMENTAL_TOTEM_ENTRY;
    CHECK(Shaman::ElementalStays(own, own));
    CHECK(!Shaman::ElementalStays(0, own));
    // Another earth totem put down in the slot (Stoneclaw 3579, Tremor 5913, Earthbind 2630, Strength of Earth 5874), or the
    // Fire Elemental Totem (15439), is not its own totem.
    for (uint32 other : { 3579u, 5913u, 2630u, 5874u, 15439u })
    {
        CHECK(!Shaman::ElementalStays(other, own));
    }
}

TEST(ShamanEarthElemental_AngeredEarthStartsAtTheFirstAttackAndEveryFifteenSeconds)
{
    // casting, a victim within the spell's radius, ready.
    CHECK(Shaman::CastsAngeredEarth(false, true, true));
    CHECK(!Shaman::CastsAngeredEarth(true, true, true));
    CHECK(!Shaman::CastsAngeredEarth(false, false, true));
    CHECK(!Shaman::CastsAngeredEarth(false, true, false));
    CHECK_EQ(Shaman::ANGERED_EARTH, uint32(36213));
    CHECK_EQ(Shaman::ANGERED_EARTH_RADIUS, 15.0f);

    // Ready at its first attack, due again fifteen seconds after each cast.
    Shaman::Cadence taunt(Shaman::ANGERED_EARTH_MS);
    CHECK_EQ(taunt.PeriodMs(), uint32(15000));
    CHECK(taunt.Ready());
    taunt.Restart();
    taunt.Tick(14999);
    CHECK(!taunt.Ready());
    taunt.Tick(1);
    CHECK(taunt.Ready());
    taunt.Restart();
    taunt.Tick(7500);
    CHECK(!taunt.Ready());
    CHECK_EQ(taunt.LeftMs(), uint32(7500));
}
