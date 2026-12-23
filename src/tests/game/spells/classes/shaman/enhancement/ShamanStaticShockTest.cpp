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

/// Tests of spells/classes/shaman/enhancement/StaticShock.cpp: the two after-hit rows it registers (Stormstrike's
/// main-hand hit 32175 and Primal Strike 73899; the off-hand hit 32176 has none), in the game's table too; the rolls an
/// ability's use makes by spell and by off-hand weapon; the rule that fires the orb (a shield, the chance, the first
/// roll or the off hand's second); and what the rows leave alone (a heal, a shaman with no talent). Scenario 1700
/// records the orb in play.

#include "support/TestHarness.h"
#include "spells/classes/shaman/enhancement/StaticShock.h"
#include "spells/classes/shaman/enhancement/LavaLash.h"
#include "spells/hooks/AfterHitHook.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "game/spells/classes/shaman/ShamanTestHelpers.h"

#include <cstddef>

using namespace ShamanTests;

namespace
{
    uint32 const STORMSTRIKE_MAIN_HAND = 32175;
    uint32 const STORMSTRIKE_OFF_HAND = 32176;
    uint32 const PRIMAL_STRIKE = 73899;
    uint32 const LAVA_LASH = 60103;
}

TEST(ShamanStaticShock_TheFileHoldsItsTwoAfterHitRowsInTheGame)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Shaman::RegisterStaticShock(registry), uint32(2));
    CHECK_EQ(registry.Count(), std::size_t(2));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(AfterHitHook::Key), std::size_t(2));
    CHECK(registry.Find<AfterHitHook>(STORMSTRIKE_MAIN_HAND) != NULL);
    CHECK(registry.Find<AfterHitHook>(PRIMAL_STRIKE) != NULL);
    // The off-hand hit never rolls; Lava Lash's row is its own file's.
    CHECK(registry.Find<AfterHitHook>(STORMSTRIKE_OFF_HAND) == NULL);
    CHECK(registry.Find<AfterHitHook>(LAVA_LASH) == NULL);
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(game.Find<AfterHitHook>(STORMSTRIKE_MAIN_HAND) == registry.Find<AfterHitHook>(STORMSTRIKE_MAIN_HAND));
    CHECK(game.Find<AfterHitHook>(PRIMAL_STRIKE) == registry.Find<AfterHitHook>(PRIMAL_STRIKE));
    CHECK(game.Find<AfterHitHook>(STORMSTRIKE_OFF_HAND) == NULL);
    CHECK(game.Find<AfterHitHook>(LAVA_LASH) != NULL);
}

TEST(ShamanStaticShock_StormstrikeRollsTwiceOnlyWithAnOffHandWeapon)
{
    CHECK_EQ(Shaman::StaticShockRolls(STORMSTRIKE_MAIN_HAND, true), uint32(2));
    CHECK_EQ(Shaman::StaticShockRolls(STORMSTRIKE_MAIN_HAND, false), uint32(1));
    CHECK_EQ(Shaman::StaticShockRolls(PRIMAL_STRIKE, true), uint32(1));
    CHECK_EQ(Shaman::StaticShockRolls(PRIMAL_STRIKE, false), uint32(1));
    CHECK_EQ(Shaman::StaticShockRolls(LAVA_LASH, true), uint32(1));
}

TEST(ShamanStaticShock_TheOrbFiresOnTheFirstRollOrTheOffHandsSecond)
{
    // A roll wins below the chance (0 to 99), as roll_chance_i rolls; 100 is the second roll never made.
    CHECK(Shaman::StaticShockFires(true, 45, 44, 100, 1));
    CHECK(!Shaman::StaticShockFires(true, 45, 45, 100, 1));
    CHECK(!Shaman::StaticShockFires(true, 45, 45, 0, 1));
    CHECK(Shaman::StaticShockFires(true, 45, 45, 44, 2));
    CHECK(!Shaman::StaticShockFires(true, 45, 45, 45, 2));
    CHECK(Shaman::StaticShockFires(true, 15, 14, 100, 2));
    // No shield or no talent, no orb whatever the rolls.
    CHECK(!Shaman::StaticShockFires(false, 45, 0, 0, 2));
    CHECK(!Shaman::StaticShockFires(true, 0, 0, 0, 2));
}

TEST(ShamanStaticShock_AHealAndAShamanWithNoTalentGetNoOrb)
{
    SpellHandlerRegistry registry;
    Shaman::RegisterStaticShock(registry);
    BareCreature shaman;
    shaman.Be(50249, 3);
    BareCreature target;
    target.Be(50249, 2);
    SpellRowStorage spellStorage;
    SpellEntry const& spell = SpellRow(spellStorage, STORMSTRIKE_MAIN_HAND);

    AfterHitContext heal(shaman, target, spell, 100, false, 0, 0, true);
    CHECK(registry.Dispatch<AfterHitHook>(STORMSTRIKE_MAIN_HAND, heal).IsContinue());
    AfterHitContext hit(shaman, target, spell, 100, false, 0, 0, false);
    CHECK(registry.Dispatch<AfterHitHook>(STORMSTRIKE_MAIN_HAND, hit).IsContinue());
    CHECK(shaman.Auras().GetSpellAuraHolderMap().empty());
    CHECK(target.Auras().GetSpellAuraHolderMap().empty());
}
