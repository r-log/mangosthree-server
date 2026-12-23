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

/// Tests of the leaves of the warlock's bane of doom (affliction/BaneOfDoom.cpp).

#include "support/TestHarness.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/PeriodicTickHook.h"
#include "spells/hooks/SelectTargetsHook.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/auras/SpellAuras.h"
#include "entities/creature/Creature.h"
#include "data/dbc/DBCStructure.h"
#include "session/WorldSession.h"
#include "spells/SpellCooldownMgr.h"
#include "ai/CreatureAI.h"
#include "spells/classes/warlock/affliction/BaneOfDoom.h"
#include "spells/handlers/SpellEffectScriptHandlers.h"
#include "game/spells/classes/warlock/WarlockTestHelpers.h"

#include <cstddef>
#include <list>

using namespace WarlockTests;

TEST(WarlockLifeTapCurses_BaneOfDoomSummonsAtItsEffectsChanceOfTheHundredRolls)
{
    // A chance of 20 takes the rolls 0 to 19 of the draws 0 to 99: 20 of them.
    uint32 hits = 0;
    for (int32 roll = 0; roll < 100; ++roll)
    {
        bool const summons = Warlock::BaneOfDoomSummons(20, roll);
        CHECK_EQ(summons, roll < 20);
        hits += summons ? 1 : 0;
    }
    CHECK_EQ(hits, uint32(20));

    // A chance of 1 takes the roll 0 alone; 0 or less never; 100 or more always.
    CHECK(Warlock::BaneOfDoomSummons(1, 0));
    CHECK(!Warlock::BaneOfDoomSummons(1, 1));
    for (int32 roll = 0; roll < 100; ++roll)
    {
        CHECK(!Warlock::BaneOfDoomSummons(0, roll));
        CHECK(!Warlock::BaneOfDoomSummons(-20, roll));
        CHECK(Warlock::BaneOfDoomSummons(100, roll));
        CHECK(Warlock::BaneOfDoomSummons(150, roll));
    }
}

TEST(WarlockLifeTapCurses_BaneOfDoomsTickRowLeavesTheTickAndOtherEffectsAlone)
{
    StoreTestEffects();
    SpellRowStorage storage;
    SpellEntry const& row = SpellRow(storage, DOOM_ROW);
    BareCreature target;
    target.Be(50249, 600020);
    HolderStorage holderStorage;
    SpellAuraHolder& holder = EmptyHolder(holderStorage);

    // The first effect's tick, a hundred times, with no caster found, so that a roll that hits casts nothing: the tick
    // is the engine's, whatever the roll.
    for (int draw = 0; draw < 100; ++draw)
    {
        uint32 amount = 777;
        PeriodicTickContext tick(target, NULL, row, EFFECT_INDEX_0, AuraHandle(holder), amount, false);
        CHECK(SpellHandlerRegistry::Game().Dispatch<PeriodicTickHook>(BANE_OF_DOOM, tick).IsContinue());
        CHECK_EQ(amount, uint32(777));
    }

    // A dummy tick and another effect are left alone.
    uint32 amount = 777;
    PeriodicTickContext dummy(target, NULL, row, EFFECT_INDEX_0, AuraHandle(holder), amount, true);
    CHECK(SpellHandlerRegistry::Game().Dispatch<PeriodicTickHook>(BANE_OF_DOOM, dummy).IsContinue());
    PeriodicTickContext second(target, NULL, row, EFFECT_INDEX_1, AuraHandle(holder), amount, false);
    CHECK(SpellHandlerRegistry::Game().Dispatch<PeriodicTickHook>(BANE_OF_DOOM, second).IsContinue());
    CHECK_EQ(amount, uint32(777));
}

TEST(WarlockLifeTapCurses_TheEbonImpsSummonTakesTheWarlockAsItsOnlyTarget)
{
    StoreTestEffects();
    BareCreature warlock;
    warlock.Be(2961, 600030);
    BareCreature other;
    other.Be(50249, 600031);
    SpellRowStorage storage;
    SpellEntry const& summon = SpellRow(storage, SUMMON_ROW);

    // The summon's effect: whatever the list held, it ends as the warlock alone, final.
    std::list<Unit*> targets;
    targets.push_back(&other);
    targets.push_back(&other);
    uint32 maxTargets = 3;
    SelectTargetsContext ctx(warlock, summon, EFFECT_INDEX_0, 63, targets, maxTargets);
    CHECK(SpellHandlerRegistry::Game().Dispatch<SelectTargetsHook>(EBON_IMP_SUMMON, ctx).IsReturn());
    CHECK_EQ(targets.size(), std::size_t(1));
    CHECK(targets.front() == &warlock);

    // The empty list a cast aimed at a point leaves gets the warlock too.
    std::list<Unit*> none;
    SelectTargetsContext empty(warlock, summon, EFFECT_INDEX_0, 63, none, maxTargets);
    CHECK(SpellHandlerRegistry::Game().Dispatch<SelectTargetsHook>(EBON_IMP_SUMMON, empty).IsReturn());
    CHECK_EQ(none.size(), std::size_t(1));
    CHECK(none.front() == &warlock);

    // An effect that is no summon keeps its list.
    SpellRowStorage auraStorage;
    SpellEntry const& aura = SpellRow(auraStorage, AURA_ROW);
    std::list<Unit*> kept;
    kept.push_back(&other);
    SelectTargetsContext notSummon(warlock, aura, EFFECT_INDEX_0, 63, kept, maxTargets);
    CHECK(SpellHandlerRegistry::Game().Dispatch<SelectTargetsHook>(EBON_IMP_SUMMON, notSummon).IsContinue());
    CHECK_EQ(kept.size(), std::size_t(1));
    CHECK(kept.front() == &other);
}
