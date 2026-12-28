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

/// Tests of rogue/subtlety/SmokeBomb.cpp: its one row at the periodic-tick hook of Smoke Bomb (76577). The cloud's
/// targeting rule is tested with spells/pipeline/TargetingRules.h; scenario 2884 reads the cloud in game.

#include "support/TestHarness.h"
#include "support/SpellHandlerGolden.h"
#include "spells/classes/rogue/subtlety/SmokeBomb.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/hooks/PeriodicTickHook.h"
#include "spells/data/tables/DamageTables.h"
#include "entities/unit/UnitAuras.h"
#include "game/spells/classes/shaman/ShamanTestHelpers.h"

#include <cstddef>
#include <utility>

TEST(RogueSmokeBomb_TheFileHoldsOnePeriodicTickRowInTheGame)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Rogue::RegisterSmokeBomb(registry), uint32(1));
    CHECK_EQ(registry.Count(), std::size_t(1));
    CHECK(registry.Find<PeriodicTickHook>(76577) != NULL);
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(PeriodicTickHook::Key), uint32(76577))));
}

TEST(RogueSmokeBomb_TheCloudStartsNoFightAndBreaksNoStealth)
{
    CHECK(Spells::IsUnnoticed(88611));
    CHECK(!Spells::IsUnnoticed(76577));
}

TEST(RogueSmokeBomb_TheCloudLandsOnAUnitImmuneToItsSchool)
{
    ShamanTests::BareCreature unit;
    unit.Be(50249, 8);
    unit.Auras().ApplySpellImmune(642, IMMUNITY_SCHOOL, SPELL_SCHOOL_MASK_ALL, true);
    ShamanTests::SpellRowStorage cloudRow;
    ShamanTests::SpellRowStorage otherRow;
    SpellEntry& cloud = const_cast<SpellEntry&>(ShamanTests::SpellRow(cloudRow, 88611));
    SpellEntry& other = const_cast<SpellEntry&>(ShamanTests::SpellRow(otherRow, 76577));
    cloud.SchoolMask = SPELL_SCHOOL_MASK_NORMAL;
    other.SchoolMask = SPELL_SCHOOL_MASK_NORMAL;
    // The immunity turns away another physical spell, not the cloud.
    CHECK(unit.Auras().IsImmuneToSpell(&other, false));
    CHECK(!unit.Auras().IsImmuneToSpell(&cloud, false));
    unit.Auras().ApplySpellImmune(642, IMMUNITY_SCHOOL, SPELL_SCHOOL_MASK_ALL, false);
}
