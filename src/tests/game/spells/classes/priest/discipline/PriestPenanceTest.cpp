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

/// Tests of priest/discipline/Penance.cpp: the one dummy-effect row it registers on Penance (47540), in the game's
/// table too and on no other spell, and the exits of its body that cast nothing: no target, a spell the table of
/// Penance's bolts lacks (an error line, the effect ended), and a context with no cast behind it, where finishing the
/// cast does nothing and the bolt's cast ends at the spell store. Which bolt is cast at a friend and at an enemy, and
/// its landing, need a map: scenario 1206 records both in play. The script runs on bare Creatures (update fields
/// allocated; no world, map, template or AI).

#include "support/TestHarness.h"
#include "spells/classes/priest/discipline/Penance.h"
#include "spells/hooks/DummyEffectHook.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/data/tables/HealTables.h"
#include "game/spells/classes/priest/PriestTestHelpers.h"

#include <cstddef>

using namespace PriestTests;

namespace
{
    uint32 const PENANCE = 47540;

    // Penance's dummy effect for `caster` at `target`, dispatched at the dummy-effect hook with no cast behind it.
    SpellHandlerOutcome<void> Effect(SpellHandlerRegistry const& registry, uint32 spellId, Unit& caster, Unit* target)
    {
        SpellRowStorage row;
        int32 value = 77;
        int32 word = 0;
        DummyEffectContext ctx(caster, target, NULL, NULL, SpellRow(row, spellId), EFFECT_INDEX_0, value, ObjectGuid(),
                               target, word);
        SpellHandlerOutcome<void> outcome = registry.Dispatch<DummyEffectHook>(spellId, ctx);
        CHECK_EQ(value, int32(77));
        CHECK_EQ(word, int32(0));
        return outcome;
    }
}

TEST(PriestPenance_TheFileHoldsOneDummyEffectRowOnPenanceInTheGameToo)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Priest::RegisterPenance(registry), uint32(1));
    CHECK_EQ(registry.Count(), std::size_t(1));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(DummyEffectHook::Key), std::size_t(1));
    CHECK(registry.Find<DummyEffectHook>(PENANCE) != NULL);
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(game.Find<DummyEffectHook>(PENANCE) == registry.Find<DummyEffectHook>(PENANCE));

    // The row is the one body of its own, not the raid buffs'; Penance's bolts hold no dummy-effect row.
    CHECK(game.Find<DummyEffectHook>(PENANCE) != game.Find<DummyEffectHook>(21562));
    for (uint32 spellId : { 47666u, 47750u, 47757u })
    {
        CHECK(registry.Find<DummyEffectHook>(spellId) == NULL);
    }
}

TEST(PriestPenance_NoTargetEndsTheEffectAndAnIdTheTableLacksEndsItWithNothingCast)
{
    SpellHandlerRegistry registry;
    Priest::RegisterPenance(registry);
    BareCreature priest;
    BareCreature friendUnit;

    // No unit target.
    CHECK(Effect(registry, PENANCE, priest, NULL).IsReturn());

    // The table holds the id the row is on: with a target (the priest himself, who is friendly to himself) and no cast
    // behind the context, finishing the cast does nothing and the heal's cast ends at the spell store, which lacks it
    // here: the effect ends, nothing lands.
    CHECK(FindPenanceSpells(PENANCE) != NULL);
    CHECK(Effect(registry, PENANCE, priest, &priest).IsReturn());
    CHECK(priest.Auras().GetSpellAuraHolderMap().empty());

    // An id of the row's body that the table lacks: the table says so, and the effect ends. The game's table holds the
    // body at 47540 alone, so the body is run through another key of a private table.
    CHECK(FindPenanceSpells(47666) == NULL);
    SpellHandlerRegistry other;
    other.Register<DummyEffectHook>(47666, registry.Find<DummyEffectHook>(PENANCE));
    CHECK(Effect(other, 47666, priest, &friendUnit).IsReturn());
    CHECK(friendUnit.Auras().GetSpellAuraHolderMap().empty());
}
