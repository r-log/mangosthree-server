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

/// Tests of the mage's Conjure Mana Gem, the script of spells/classes/mage/arcane/ConjureManaGem.cpp:
/// its rows at the hooks it registers them on, as the client's data holds the spells they name.

#include "support/TestHarness.h"
#include "support/SpellHandlerGolden.h"
#include "spells/classes/mage/Mage.h"
#include "game/spells/classes/mage/MageTestHelpers.h"
#include "spells/hooks/DummyEffectHook.h"
#include "spells/hooks/LaunchHook.h"

#include <cstddef>
#include <utility>

using namespace MageTests;

namespace
{
    // Conjure Mana Gem's eight ranks, which share one body at the dummy-effect hook.
    uint32 const CONJURE_MANA_GEM_IDS[] = { 759, 3552, 10053, 10054, 27101, 42985, 42986, 74624 };
}

TEST(MageScripts_ConjureManaGemsEightRanksShareOneDummyEffectBody)
{
    SpellHandlerRegistry registry;
    RegisterMageScripts(registry);
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CheckRowsInTheGame<DummyEffectHook>(registry, CONJURE_MANA_GEM_IDS);
    SpellHandler<DummyEffectHook>::Function const body = registry.Find<DummyEffectHook>(759);
    CHECK(body != NULL);
    for (uint32 spellId : CONJURE_MANA_GEM_IDS)
    {
        CHECK(registry.Find<DummyEffectHook>(spellId) == body);
        CHECK(game.Find<DummyEffectHook>(spellId) == body);
        CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(DummyEffectHook::Key), spellId)));
        CHECK(game.Find<LaunchHook>(spellId) == NULL);
    }

    // The recharge spell (54408) and the talent's ranks hold no row.
    for (uint32 spellId : { 54408u, 31584u, 31585u, 5405u })
    {
        CHECK(game.Find<DummyEffectHook>(spellId) == NULL);
    }
}

TEST(MageScripts_ConjureManaGemsRowRunsForTheSecondEffectAlone)
{
    SpellHandlerRegistry registry;
    RegisterMageScripts(registry);
    BareCreature caster;
    SpellRowStorage row;
    int32 value = 11;
    int32 word = 2;

    // The first and third effects (the item's creation is another effect's) run on: Continue, nothing changed.
    for (SpellEffectIndex effect : { EFFECT_INDEX_0, EFFECT_INDEX_2 })
    {
        DummyEffectContext other(caster, &caster, NULL, NULL, SpellRow(row, 759), effect, value, ObjectGuid(), &caster,
                                 word);
        SpellHandlerOutcome<void> outcome = registry.Dispatch<DummyEffectHook>(759, other);
        CHECK(outcome.IsContinue());
        CHECK(!outcome.IsReturn());
    }

    // The second effect for a caster that is no player ends the effect, with nothing cast.
    DummyEffectContext second(caster, &caster, NULL, NULL, SpellRow(row, 759), EFFECT_INDEX_1, value, ObjectGuid(),
                              &caster, word);
    SpellHandlerOutcome<void> outcome = registry.Dispatch<DummyEffectHook>(759, second);
    CHECK(outcome.IsReturn());
    CHECK(!outcome.IsContinue());
    CHECK_EQ(value, int32(11));
    CHECK_EQ(word, int32(2));
    CHECK(caster.Auras().GetSpellAuraHolderMap().empty());
}
