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

/// Tests of spells/classes/shaman/enhancement/LavaLash.cpp: the three rows it registers on Lava Lash (60103: the cast
/// check, the done-damage row and the after-hit row), in the game's table too; the cast rule with and without an
/// off-hand weapon; the Flametongue bonus both ways; and what the rows do for a caster who wields nothing. Scenario 1701
/// records the cast and the amounts in play.

#include "TestHarness.h"
#include "spells/classes/shaman/enhancement/LavaLash.h"
#include "spells/SpellScriptHooks.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/shaman/ShamanTestHelpers.h"

#include <cstddef>

using namespace ShamanTests;

namespace
{
    uint32 const LAVA_LASH = 60103;
}

TEST(ShamanLavaLash_TheFileHoldsItsThreeRowsOnLavaLashInTheGame)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Shaman::RegisterLavaLash(registry), uint32(3));
    CHECK_EQ(registry.Count(), std::size_t(3));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK(registry.Find<CheckCastHook>(LAVA_LASH) != NULL);
    CHECK(registry.Find<DamageDoneHook>(LAVA_LASH) != NULL);
    CHECK(registry.Find<AfterHitHook>(LAVA_LASH) != NULL);
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(game.Find<CheckCastHook>(LAVA_LASH) == registry.Find<CheckCastHook>(LAVA_LASH));
    CHECK(game.Find<DamageDoneHook>(LAVA_LASH) == registry.Find<DamageDoneHook>(LAVA_LASH));
    CHECK(game.Find<AfterHitHook>(LAVA_LASH) == registry.Find<AfterHitHook>(LAVA_LASH));
}

TEST(ShamanLavaLash_TheCastNeedsAnOffHandWeapon)
{
    CHECK(Shaman::LavaLashCastable(true));
    CHECK(!Shaman::LavaLashCastable(false));

    // A caster who wields no weapon is refused with the off-hand result (32) by the game's row.
    SpellRowStorage storage;
    SpellEntry const& lash = SpellRow(storage, LAVA_LASH);
    BareCreature shaman;
    shaman.Be(50249, 3);
    BareCreature target;
    target.Be(50249, 2);
    CheckCastContext check(shaman, &target, lash, true);
    SpellHandlerOutcome<SpellCastResult> const refused =
        SpellHandlerRegistry::Game().Dispatch<CheckCastHook>(LAVA_LASH, check);
    CHECK(refused.IsReturn());
    CHECK_EQ(int32(refused.GetValue()), int32(SPELL_FAILED_EQUIPPED_ITEM_CLASS_OFFHAND));
}

TEST(ShamanLavaLash_TheBonusIsThePercentOnlyForAFlametongueOffHand)
{
    CHECK_EQ(Shaman::LavaLashBonus(true, 40), 1.4f);
    CHECK_EQ(Shaman::LavaLashBonus(false, 40), 1.0f);
    CHECK_EQ(Shaman::LavaLashBonus(true, 0), 1.0f);
}

TEST(ShamanLavaLash_TheDamageAndHitRowsLeaveAnUnarmedCasterAlone)
{
    SpellRowStorage storage;
    SpellEntry const& lash = SpellRow(storage, LAVA_LASH);
    BareCreature shaman;
    shaman.Be(50249, 3);
    BareCreature target;
    target.Be(50249, 2);
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();

    float done = 1.0f;
    DamageDoneContext damage(shaman, target, lash, SPELL_DIRECT_DAMAGE, done);
    CHECK(game.Dispatch<DamageDoneHook>(LAVA_LASH, damage).IsContinue());
    CHECK_EQ(done, 1.0f);

    AfterHitContext hit(shaman, target, lash, 100, false, 0, 0, false);
    CHECK(game.Dispatch<AfterHitHook>(LAVA_LASH, hit).IsContinue());
    CHECK(shaman.GetSpellAuraHolderMap().empty());
    CHECK(target.GetSpellAuraHolderMap().empty());
}
