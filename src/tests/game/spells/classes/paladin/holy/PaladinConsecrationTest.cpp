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

/// Tests of spells/classes/paladin/holy/Consecration.cpp: the two rows it registers, in the game's table and the
/// golden too; what the target row leaves of the aura effect's list (the caster alone: the enemies around the cast
/// are taken out, the other effect's list is not touched); what makes a creature the ground of a paladin (the entry
/// 82366 summons, standing, summoned by him); which holder of the aura casts (the paladin's own); and what the tick
/// row does for a paladin who is in no world, whose ground no search can find (nothing is cast and the tick
/// ends there), for a holder on another unit (the tick ends there), for another effect, and for an aura with no
/// caster. The ticks on the consecrated ground are scenario 2052's.

#include "support/TestHarness.h"
#include "support/SpellHandlerGolden.h"
#include "spells/classes/paladin/holy/Consecration.h"
#include "game/spells/classes/paladin/PaladinTestHelpers.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/PeriodicTickHook.h"
#include "spells/hooks/SelectTargetsHook.h"

#include <cstddef>
#include <list>
#include <utility>

using namespace PaladinTests;

namespace
{
    uint32 const CONSECRATION = 26573;
    uint32 const CONSECRATION_GROUND = 43499;

    /// The guid of a unit of the entry and counter, as a summon carries it.
    ObjectGuid GuidOf(uint32 entry, uint32 counter)
    {
        return UnitGuid(entry, counter);
    }
}

TEST(PaladinConsecration_TheFileHoldsItsTwoRowsInTheGameAndTheGolden)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Paladin::RegisterConsecration(registry), uint32(2));
    CHECK_EQ(registry.Count(), std::size_t(2));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(PeriodicTickHook::Key), std::size_t(1));
    CHECK_EQ(registry.CountAt(SelectTargetsHook::Key), std::size_t(1));
    CHECK(registry.Find<PeriodicTickHook>(CONSECRATION) != NULL);
    CHECK(registry.Find<SelectTargetsHook>(CONSECRATION) != NULL);
    CHECK(SpellHandlerRegistry::Game().Find<PeriodicTickHook>(CONSECRATION) ==
          registry.Find<PeriodicTickHook>(CONSECRATION));
    CHECK(SpellHandlerRegistry::Game().Find<SelectTargetsHook>(CONSECRATION) ==
          registry.Find<SelectTargetsHook>(CONSECRATION));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(PeriodicTickHook::Key), CONSECRATION)));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(SelectTargetsHook::Key), CONSECRATION)));

    // The tick spell and the summon spell hold no row of this file.
    for (uint32 spellId : { CONSECRATION_TICK, 82366u, CONSECRATION_GROUND })
    {
        CHECK(registry.Find<PeriodicTickHook>(spellId) == NULL);
        CHECK(registry.Find<SelectTargetsHook>(spellId) == NULL);
    }
}

TEST(PaladinConsecration_TheTargetRowLeavesTheCasterAloneInTheAuraEffectsList)
{
    SpellHandlerRegistry registry;
    Paladin::RegisterConsecration(registry);
    BareCreature paladin;
    paladin.Be(50249, 3);
    BareCreature first;
    first.Be(50249, 4);
    BareCreature second;
    second.Be(50249, 5);
    SpellRowStorage storage;
    SpellEntry const& consecration = SpellRow(storage, CONSECRATION);
    uint32 maxTargets = 0;

    // The list the engine builds for effect 1: the caster (the first target type), then every enemy around the cast
    // (the second). Both calls of the target fill pass the row the one list: it keeps the caster and nothing else, a
    // null entry included, wherever the caster stands in it.
    for (uint32 mode : { uint32(TARGET_SELF), uint32(TARGET_ALL_ENEMY_IN_AREA_INSTANT) })
    {
        std::list<Unit*> list = { &paladin, &first, NULL, &second };
        SelectTargetsContext ctx(paladin, consecration, EFFECT_INDEX_1, mode, list, maxTargets);
        CHECK(registry.Dispatch<SelectTargetsHook>(CONSECRATION, ctx).IsContinue());
        CHECK_EQ(list.size(), std::size_t(1));
        CHECK(list.front() == &paladin);
        CHECK_EQ(maxTargets, uint32(0));
    }
    {
        std::list<Unit*> middle = { &first, &paladin, &second };
        SelectTargetsContext ctx(paladin, consecration, EFFECT_INDEX_1, TARGET_ALL_ENEMY_IN_AREA_INSTANT, middle,
                                 maxTargets);
        CHECK(registry.Dispatch<SelectTargetsHook>(CONSECRATION, ctx).IsContinue());
        CHECK_EQ(middle.size(), std::size_t(1));
        CHECK(middle.front() == &paladin);
    }

    // A list that holds the caster alone is left as it is.
    {
        std::list<Unit*> alone = { &paladin };
        SelectTargetsContext ctx(paladin, consecration, EFFECT_INDEX_1, TARGET_SELF, alone, maxTargets);
        CHECK(registry.Dispatch<SelectTargetsHook>(CONSECRATION, ctx).IsContinue());
        CHECK_EQ(alone.size(), std::size_t(1));
        CHECK(alone.front() == &paladin);
    }

    // The other effects have lists of their own (effect 2, the trigger of the summon, has the caster's point):
    // untouched.
    for (SpellEffectIndex effect : { EFFECT_INDEX_0, EFFECT_INDEX_2 })
    {
        std::list<Unit*> list = { &paladin, &first, &second };
        SelectTargetsContext ctx(paladin, consecration, effect, TARGET_ALL_ENEMY_IN_AREA_INSTANT, list, maxTargets);
        CHECK(registry.Dispatch<SelectTargetsHook>(CONSECRATION, ctx).IsContinue());
        CHECK_EQ(list.size(), std::size_t(3));
    }
}

TEST(PaladinConsecration_TheGroundIsTheStandingCreatureOfTheEntryTheSummonMakesSummonedByThePaladin)
{
    ObjectGuid const paladin = GuidOf(50249, 3);
    ObjectGuid const other = GuidOf(50249, 4);

    CHECK(Paladin::IsConsecrationGround(CONSECRATION_GROUND, true, paladin, paladin));

    // Another entry, a dead ground, another paladin's ground: none is his.
    CHECK(!Paladin::IsConsecrationGround(50249, true, paladin, paladin));
    CHECK(!Paladin::IsConsecrationGround(CONSECRATION_GROUND, false, paladin, paladin));
    CHECK(!Paladin::IsConsecrationGround(CONSECRATION_GROUND, true, other, paladin));

    // A paladin with no guid owns no ground, not even one that names no summoner.
    CHECK(!Paladin::IsConsecrationGround(CONSECRATION_GROUND, true, ObjectGuid(), ObjectGuid()));
}

TEST(PaladinConsecration_ATickWithNoGroundCastsNothingAndEndsTheTickOfItsOneEffect)
{
    SpellHandlerRegistry registry;
    Paladin::RegisterConsecration(registry);
    BareCreature paladin;
    paladin.Be(50249, 3);
    SpellRowStorage storage;
    SpellEntry const& consecration = SpellRow(storage, CONSECRATION);
    HolderStorage holderStorage;
    uint32 amount = 0;

    // The tick of the aura's second effect (the dummy that ticks every second): a paladin who is in no world has no
    // ground to find; nothing is cast, and the tick is the script's whole.
    {
        PeriodicTickContext tick(paladin, &paladin, consecration, EFFECT_INDEX_1,
                                 AuraHandle(EmptyHolder(holderStorage)), amount, true);
        CHECK(registry.Dispatch<PeriodicTickHook>(CONSECRATION, tick).IsReturn());
    }
    CHECK(paladin.Auras().GetSpellAuraHolderMap().empty());

    // The cast's other effects are not this row's: the engine goes on with them.
    for (SpellEffectIndex effect : { EFFECT_INDEX_0, EFFECT_INDEX_2 })
    {
        PeriodicTickContext other(paladin, &paladin, consecration, effect, AuraHandle(EmptyHolder(holderStorage)),
                                  amount, true);
        CHECK(registry.Dispatch<PeriodicTickHook>(CONSECRATION, other).IsContinue());
    }

    // An aura whose caster is gone has no paladin to cast: the tick goes on.
    PeriodicTickContext orphan(paladin, NULL, consecration, EFFECT_INDEX_1, AuraHandle(EmptyHolder(holderStorage)),
                               amount, true);
    CHECK(registry.Dispatch<PeriodicTickHook>(CONSECRATION, orphan).IsContinue());
}

TEST(PaladinConsecration_OnlyTheHolderOnThePaladinHimselfCastsTheTick)
{
    ObjectGuid const paladin = GuidOf(50249, 3);
    ObjectGuid const enemy = GuidOf(50249, 4);

    // The holder on the paladin is the one that casts; one on an enemy the area aura reached is not, and a paladin with
    // no guid owns no holder (two units of no guid are not the same unit).
    CHECK(Paladin::IsConsecrationOwnHolder(paladin, paladin));
    CHECK(!Paladin::IsConsecrationOwnHolder(enemy, paladin));
    CHECK(!Paladin::IsConsecrationOwnHolder(paladin, enemy));
    CHECK(!Paladin::IsConsecrationOwnHolder(ObjectGuid(), ObjectGuid()));
}

TEST(PaladinConsecration_ATickOfAHolderOnAnotherUnitEndsAtOnceAndCastsNothing)
{
    SpellHandlerRegistry registry;
    Paladin::RegisterConsecration(registry);
    BareCreature paladin;
    paladin.Be(50249, 3);
    BareCreature enemy;
    enemy.Be(50249, 4);
    SpellRowStorage storage;
    SpellEntry const& consecration = SpellRow(storage, CONSECRATION);
    HolderStorage holderStorage;
    uint32 amount = 0;

    // The holder on the enemy is the paladin's (he is its caster) and ticks the same effect; the row ends the tick
    // before it looks for a ground, so nothing is cast (the enemies around a cast would otherwise each add one).
    {
        PeriodicTickContext tick(enemy, &paladin, consecration, EFFECT_INDEX_1,
                                 AuraHandle(EmptyHolder(holderStorage)), amount, true);
        CHECK(registry.Dispatch<PeriodicTickHook>(CONSECRATION, tick).IsReturn());
    }
    CHECK(paladin.Auras().GetSpellAuraHolderMap().empty());
    CHECK(enemy.Auras().GetSpellAuraHolderMap().empty());

    // Another effect of that holder is not this row's.
    PeriodicTickContext other(enemy, &paladin, consecration, EFFECT_INDEX_2, AuraHandle(EmptyHolder(holderStorage)),
                              amount, true);
    CHECK(registry.Dispatch<PeriodicTickHook>(CONSECRATION, other).IsContinue());
}
