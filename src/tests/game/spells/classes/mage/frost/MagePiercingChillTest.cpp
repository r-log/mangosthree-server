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

/// Tests of the mage's Piercing Chill, the script of spells/classes/mage/frost/PiercingChill.cpp:
/// its leaves and its rows at the hooks it registers them on, as the client's data holds the spells
/// they name.

#include "support/TestHarness.h"
#include "spells/classes/mage/Mage.h"
#include "spells/classes/mage/frost/PiercingChill.h"
#include "spells/classes/mage/frost/FrostShared.h"
#include "game/spells/classes/mage/MageTestHelpers.h"
#include "spells/hooks/SelectTargetsHook.h"

#include <cstddef>
#include <list>

using namespace MageTests;

namespace
{
    // Places `unit` in map 0's world frame at (x, y, 0), in no world.
    void PlaceAt(Unit& unit, float x, float y)
    {
        unit.Place().EnterFrame(Geometry::Frame::World(0, 0), Geometry::Vector3(x, y, 0.0f), 0.0f);
    }
}

TEST(MageScripts_PiercingChillsCountIsTheRanksEffectValue)
{
    // Rank 1's effect 0 value is 1 and rank 2's 2, as the client's data holds them; the count is read from the store.
    // Piercing Ice, Frostbolt and no spell are no rank.
    AddPiercingChillRanks();
    CHECK_EQ(Mage::PiercingChillCount(83156), int32(1));
    CHECK_EQ(Mage::PiercingChillCount(83157), int32(2));
    CHECK_EQ(Mage::PiercingChillCount(11151), int32(0));
    CHECK_EQ(Mage::PiercingChillCount(116), int32(0));
    CHECK_EQ(Mage::PiercingChillCount(0), int32(0));
}

TEST(MageScripts_NearestKeepsTheCountNearestItsPointNearestFirstEachOnce)
{
    // The Frostbolt's target at the origin, which is the point measured from, and three more units at 3, 9 and 9.5
    // yards from it, listed out of order with the target among them, as the engine's area fill lists them.
    BareCreature target;
    BareCreature at3;
    BareCreature at9;
    BareCreature at9Half;
    PlaceAt(target, 0.0f, 0.0f);
    PlaceAt(at3, 0.0f, 3.0f);
    PlaceAt(at9, 0.0f, -9.0f);
    PlaceAt(at9Half, 0.0f, 9.5f);
    auto filled = [&]()
    {
        std::list<Unit*> list;
        list.push_back(&at9);
        list.push_back(&at9Half);
        list.push_back(&target);
        list.push_back(&at3);
        return list;
    };

    // Count 2: the target, at no distance from itself, then the unit at 3 yards. Count 1: the target alone.
    std::list<Unit*> two = filled();
    Mage::Nearest(two, target, 2);
    CHECK_EQ(two.size(), std::size_t(2));
    CHECK(two.front() == &target);
    CHECK(two.back() == &at3);
    std::list<Unit*> one = filled();
    Mage::Nearest(one, target, 1);
    CHECK_EQ(one.size(), std::size_t(1));
    CHECK(one.front() == &target);

    // A count above the units leaves every one of them, nearest first; a count of 0 or less empties the list.
    std::list<Unit*> all = filled();
    Mage::Nearest(all, target, 9);
    CHECK_EQ(all.size(), std::size_t(4));
    CHECK(all.front() == &target);
    CHECK(all.back() == &at9Half);
    std::list<Unit*> none = filled();
    Mage::Nearest(none, target, 0);
    CHECK(none.empty());
    std::list<Unit*> below = filled();
    Mage::Nearest(below, target, -1);
    CHECK(below.empty());

    // A unit listed twice counts once, and an empty entry is no unit.
    std::list<Unit*> twice;
    twice.push_back(&at9);
    twice.push_back(NULL);
    twice.push_back(&at9);
    twice.push_back(&target);
    twice.push_back(&target);
    Mage::Nearest(twice, target, 2);
    CHECK_EQ(twice.size(), std::size_t(2));
    CHECK(twice.front() == &target);
    CHECK(twice.back() == &at9);
}

TEST(MageScripts_PiercingChillsChillKeepsTheCountNearestItsTargetTheTargetFirst)
{
    AddPiercingChillRanks();
    SpellHandlerRegistry registry;
    RegisterMageScripts(registry);
    CheckRowsInTheGame<SelectTargetsHook>(registry, PIERCING_CHILL_CHILL_IDS);
    BareCreature untalented;
    BareCreature rankOne;
    BareCreature rankTwo;
    HolderStorage rankOneStorage;
    HolderStorage rankTwoStorage;
    rankOne.HoldAura(83156, EmptyHolder(rankOneStorage));
    rankTwo.HoldAura(83157, EmptyHolder(rankTwoStorage));
    BareCreature target;
    BareCreature at3;
    BareCreature at9;
    BareCreature at9Half;
    PlaceAt(target, 0.0f, 0.0f);
    PlaceAt(at3, 0.0f, 3.0f);
    PlaceAt(at9, 0.0f, -9.0f);
    PlaceAt(at9Half, 0.0f, 9.5f);
    SpellRowStorage row;

    // The engine's list for an effect: the explicit target, then the area around it, the target among it again.
    auto filled = [&]()
    {
        std::list<Unit*> list;
        list.push_back(&target);
        list.push_back(&at9);
        list.push_back(&at9Half);
        list.push_back(&target);
        list.push_back(&at3);
        return list;
    };

    // Rank 2, both of the chill's effects: the target first, then the unit at 3 yards; the cut count is untouched and
    // the list is final.
    for (SpellEffectIndex eff : { EFFECT_INDEX_0, EFFECT_INDEX_2 })
    {
        std::list<Unit*> targets = filled();
        uint32 maxTargets = 0;
        SelectTargetsContext ctx(rankTwo, SpellRow(row, 83154), eff, TARGET_ALL_ENEMY_IN_AREA_INSTANT, targets,
                                 maxTargets, &target);
        CHECK(registry.Dispatch<SelectTargetsHook>(83154, ctx).IsReturn());
        CHECK_EQ(targets.size(), std::size_t(2));
        CHECK(targets.front() == &target);
        CHECK(targets.back() == &at3);
        CHECK_EQ(maxTargets, uint32(0));
    }

    // Rank 1: the target alone. No rank: nothing is left.
    std::list<Unit*> rankOneTargets = filled();
    uint32 maxTargets = 0;
    SelectTargetsContext rankOneCtx(rankOne, SpellRow(row, 83154), EFFECT_INDEX_0, TARGET_ALL_ENEMY_IN_AREA_INSTANT,
                                    rankOneTargets, maxTargets, &target);
    CHECK(registry.Dispatch<SelectTargetsHook>(83154, rankOneCtx).IsReturn());
    CHECK_EQ(rankOneTargets.size(), std::size_t(1));
    CHECK(rankOneTargets.front() == &target);
    std::list<Unit*> untalentedTargets = filled();
    SelectTargetsContext untalentedCtx(untalented, SpellRow(row, 83154), EFFECT_INDEX_0,
                                       TARGET_ALL_ENEMY_IN_AREA_INSTANT, untalentedTargets, maxTargets, &target);
    CHECK(registry.Dispatch<SelectTargetsHook>(83154, untalentedCtx).IsReturn());
    CHECK(untalentedTargets.empty());

    // No other unit within the chill's radius, the engine's list the target twice: rank 2 and rank 1 alike chill the
    // target alone, once.
    for (BareCreature* ranked : { &rankTwo, &rankOne })
    {
        std::list<Unit*> alone(2, &target);
        SelectTargetsContext aloneCtx(*ranked, SpellRow(row, 83154), EFFECT_INDEX_0, TARGET_ALL_ENEMY_IN_AREA_INSTANT,
                                      alone, maxTargets, &target);
        CHECK(registry.Dispatch<SelectTargetsHook>(83154, aloneCtx).IsReturn());
        CHECK_EQ(alone.size(), std::size_t(1));
        CHECK(alone.front() == &target);
    }

    // A cast with no explicit unit target: the engine's list stays, its cut after the hook is set to the count, and
    // the list is not final.
    std::list<Unit*> noTarget;
    noTarget.push_back(&at9);
    noTarget.push_back(&at3);
    noTarget.push_back(&at9Half);
    SelectTargetsContext untargeted(rankTwo, SpellRow(row, 83154), EFFECT_INDEX_0, TARGET_ALL_ENEMY_IN_AREA_INSTANT,
                                    noTarget, maxTargets);
    CHECK(registry.Dispatch<SelectTargetsHook>(83154, untargeted).IsContinue());
    CHECK_EQ(noTarget.size(), std::size_t(3));
    CHECK_EQ(maxTargets, uint32(2));

    // A dead target, which the engine lists as the explicit target and its area fill leaves out: it is no candidate,
    // and the two units nearest where it lies are kept, nearest first.
    target.LieDead();
    CHECK(!target.IsAlive());
    std::list<Unit*> deadTarget;
    deadTarget.push_back(&target);
    deadTarget.push_back(&at9);
    deadTarget.push_back(&at9Half);
    deadTarget.push_back(&at3);
    maxTargets = 0;
    SelectTargetsContext killed(rankTwo, SpellRow(row, 83154), EFFECT_INDEX_0, TARGET_ALL_ENEMY_IN_AREA_INSTANT,
                                deadTarget, maxTargets, &target);
    CHECK(registry.Dispatch<SelectTargetsHook>(83154, killed).IsReturn());
    CHECK_EQ(deadTarget.size(), std::size_t(2));
    CHECK(deadTarget.front() == &at3);
    CHECK(deadTarget.back() == &at9);
    CHECK_EQ(maxTargets, uint32(0));
}
