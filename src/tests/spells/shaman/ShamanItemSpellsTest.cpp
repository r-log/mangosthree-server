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

/// Tests of spells/classes/shaman/ItemSpells.cpp: the three rows it registers, in the game's table too, the two gates of
/// the ticks, what each tick does for a unit that holds no Lightning Shield and has no totem down, and the Stormstrike
/// set bonus's row. Scenario 1663 records both set spells in play and scenario 1702 the Stormstrike buff.

#include "TestHarness.h"
#include "spells/classes/shaman/ItemSpells.h"
#include "spells/SpellScriptHooks.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/shaman/ShamanTestHelpers.h"

#include <cstddef>

using namespace ShamanTests;

namespace
{
    uint32 const LIGHTNING_SHIELD_SET = 28820;
    uint32 const TOTEMIC_MASTERY_SET = 38443;
    uint32 const STORMSTRIKE = 17364;
}

TEST(ShamanItemSpells_TheFileHoldsItsThreeRowsInTheGame)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Shaman::RegisterItemSpells(registry), uint32(3));
    CHECK_EQ(registry.Count(), std::size_t(3));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(PeriodicTickHook::Key), std::size_t(2));
    CHECK_EQ(registry.CountAt(AfterCastHook::Key), std::size_t(1));
    CHECK(registry.Find<AfterCastHook>(STORMSTRIKE) != NULL);
    CHECK(SpellHandlerRegistry::Game().Find<AfterCastHook>(STORMSTRIKE) == registry.Find<AfterCastHook>(STORMSTRIKE));
    CHECK(registry.Find<PeriodicTickHook>(LIGHTNING_SHIELD_SET) != NULL);
    CHECK(registry.Find<PeriodicTickHook>(TOTEMIC_MASTERY_SET) != NULL);
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(game.Find<PeriodicTickHook>(LIGHTNING_SHIELD_SET) == registry.Find<PeriodicTickHook>(LIGHTNING_SHIELD_SET));
    CHECK(game.Find<PeriodicTickHook>(TOTEMIC_MASTERY_SET) == registry.Find<PeriodicTickHook>(TOTEMIC_MASTERY_SET));
}

TEST(ShamanItemSpells_TheTicksGoOnTheirHoldersState)
{
    // 28820 stays while its holder holds a Lightning Shield and goes when he holds none.
    CHECK(Shaman::LightningShieldSetKeeps(true));
    CHECK(!Shaman::LightningShieldSetKeeps(false));
    // 38443 casts Totemic Mastery while all four totem slots are used and takes it off otherwise.
    CHECK(Shaman::TotemicMasteryCasts(true));
    CHECK(!Shaman::TotemicMasteryCasts(false));
}

TEST(ShamanItemSpells_TheTicksAreTheScriptsEvenForAUnitWithNothingToChange)
{
    SpellRowStorage setStorage;
    SpellEntry const& lightningSet = SpellRow(setStorage, LIGHTNING_SHIELD_SET);
    SpellRowStorage masteryStorage;
    SpellEntry const& masterySet = SpellRow(masteryStorage, TOTEMIC_MASTERY_SET);
    BareCreature wearer;
    wearer.Be(50249, 1);
    HolderStorage holderStorage;
    SpellAuraHolder& holder = EmptyHolder(holderStorage);
    uint32 amount = 0;
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();

    // The wearer holds no Lightning Shield: 28820's tick takes the aura off (there is none to take) and ends the tick, so
    // the engine looks for no trigger spell (18350, which the client data lacks).
    PeriodicTickContext shield(wearer, &wearer, lightningSet, EFFECT_INDEX_1, AuraHandle(holder), amount, true);
    CHECK(game.Dispatch<PeriodicTickHook>(LIGHTNING_SHIELD_SET, shield).IsReturn());
    // He has no totem down: 38443's tick takes 38437 off (there is none to take) and ends the tick.
    PeriodicTickContext mastery(wearer, &wearer, masterySet, EFFECT_INDEX_0, AuraHandle(holder), amount, true);
    CHECK(game.Dispatch<PeriodicTickHook>(TOTEMIC_MASTERY_SET, mastery).IsReturn());
    CHECK_EQ(wearer.GetSpellAuraHolderMap().size(), std::size_t(0));
}

TEST(ShamanItemSpells_AStormstrikeGivesTheBuffOnlyToAHolderOfTheSetBonus)
{
    CHECK(Shaman::StormstrikeSetBuffs(true));
    CHECK(!Shaman::StormstrikeSetBuffs(false));

    // A shaman with no set bonus casts Stormstrike: the row goes on and casts nothing.
    SpellRowStorage storage;
    SpellEntry const& stormstrike = SpellRow(storage, STORMSTRIKE);
    BareCreature shaman;
    shaman.Be(50249, 3);
    AfterCastContext cast(shaman, stormstrike, 1, NULL, false, 0.0f, 0.0f, 0.0f, 0);
    CHECK(SpellHandlerRegistry::Game().Dispatch<AfterCastHook>(STORMSTRIKE, cast).IsContinue());
    CHECK(shaman.GetSpellAuraHolderMap().empty());
}
