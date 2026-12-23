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

/// Tests of spells/classes/shaman/elemental/Fulmination.cpp: the after-hit row it registers on Earth Shock (8042), in the
/// game's table too; the surplus (the charges above 3, at most 6); the damage (the surplus times an orb, never the bare
/// base); and what the row leaves alone (a heal, a shaman with no talent). Scenario 1688 records the hit and the shield in
/// play.

#include "support/TestHarness.h"
#include "spells/classes/shaman/elemental/Fulmination.h"
#include "spells/hooks/AfterHitHook.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "game/spells/classes/shaman/ShamanTestHelpers.h"

#include <cstddef>

using namespace ShamanTests;

namespace
{
    uint32 const EARTH_SHOCK = 8042;
}

TEST(ShamanFulmination_TheFileHoldsItsAfterHitRowOnEarthShockInTheGame)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Shaman::RegisterFulmination(registry), uint32(1));
    CHECK_EQ(registry.Count(), std::size_t(1));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(AfterHitHook::Key), std::size_t(1));
    CHECK(registry.Find<AfterHitHook>(EARTH_SHOCK) != NULL);
    CHECK(SpellHandlerRegistry::Game().Find<AfterHitHook>(EARTH_SHOCK) == registry.Find<AfterHitHook>(EARTH_SHOCK));
}

TEST(ShamanFulmination_TheSurplusIsTheChargesAboveThreeAtMostSix)
{
    CHECK_EQ(Shaman::FulminationSurplus(0, 3, 9), uint32(0));
    CHECK_EQ(Shaman::FulminationSurplus(2, 3, 9), uint32(0));
    CHECK_EQ(Shaman::FulminationSurplus(3, 3, 9), uint32(0));
    CHECK_EQ(Shaman::FulminationSurplus(4, 3, 9), uint32(1));
    CHECK_EQ(Shaman::FulminationSurplus(5, 3, 9), uint32(2));
    CHECK_EQ(Shaman::FulminationSurplus(9, 3, 9), uint32(6));
    // A shield above the 9 it can hold is spent no further than 6.
    CHECK_EQ(Shaman::FulminationSurplus(12, 3, 9), uint32(6));
    // The client's numbers ride in: no kept count, or a cap not above it, spends nothing.
    CHECK_EQ(Shaman::FulminationSurplus(9, 0, 9), uint32(0));
    CHECK_EQ(Shaman::FulminationSurplus(9, 3, 3), uint32(0));
    CHECK_EQ(Shaman::FulminationSurplus(9, 3, 7), uint32(4));
}

TEST(ShamanFulmination_TheDamageIsTheSurplusTimesAnOrbAndNothingForNoSurplusOrNoOrb)
{
    CHECK_EQ(Shaman::FulminationDamage(6, 1200), 7200);
    CHECK_EQ(Shaman::FulminationDamage(1, 1200), 1200);
    CHECK_EQ(Shaman::FulminationDamage(2, 1200), 2400);
    CHECK_EQ(Shaman::FulminationDamage(0, 1200), 0);
    CHECK_EQ(Shaman::FulminationDamage(6, 0), 0);
    CHECK_EQ(Shaman::FulminationDamage(6, -5), 0);
}

TEST(ShamanFulmination_AnOrbWithSpellPowerIsNotTheBareBaseSoTheHitIsNotSixTimesTheBase)
{
    // An orb of 600 base and 800 from spell power (0.267 of about 3000): the hit is six of 1400, not six of 600.
    int32 const bare = 600;
    int32 const orb = bare + 800;
    CHECK_EQ(Shaman::FulminationDamage(6, orb), 8400);
    CHECK(Shaman::FulminationDamage(6, orb) != Shaman::FulminationDamage(6, bare));
}

TEST(ShamanFulmination_AHealAndAShamanWithNoTalentCastNothing)
{
    SpellHandlerRegistry registry;
    Shaman::RegisterFulmination(registry);
    BareCreature shaman;
    shaman.Be(50249, 3);
    BareCreature target;
    target.Be(50249, 2);
    SpellRowStorage spellStorage;
    SpellEntry const& spell = SpellRow(spellStorage, EARTH_SHOCK);

    // A heal, and a hit by a shaman who holds neither the talent nor a shield: the row goes on and casts nothing.
    AfterHitContext heal(shaman, target, spell, 100, false, 0, 0, true);
    CHECK(registry.Dispatch<AfterHitHook>(EARTH_SHOCK, heal).IsContinue());
    AfterHitContext hit(shaman, target, spell, 100, false, 0, 0, false);
    CHECK(registry.Dispatch<AfterHitHook>(EARTH_SHOCK, hit).IsContinue());
    CHECK(shaman.Auras().GetSpellAuraHolderMap().empty());
    CHECK(target.Auras().GetSpellAuraHolderMap().empty());
}
