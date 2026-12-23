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

/// Tests of spells/classes/paladin/retribution/LongArmOfTheLaw.cpp: the file registers no row (its body is called by
/// Judgement's cast-end row); the distance between two units' centres (positions only, no combat reach, 3 dimensions,
/// none for units of different frames); the 15 yards the talent's text names (at or further); and the body, which casts
/// nothing for a paladin who holds neither rank or has no target. The speed on him, its 4 s and 45 percent, the
/// Judgement at ten yards that gives none and the range the talent's partner Improved Judgement gives are scenario
/// 2070's: a cast needs a map. Rank 1's 50 percent is a random roll and is not judged anywhere.

#include "support/TestHarness.h"
#include "spells/classes/paladin/retribution/LongArmOfTheLaw.h"
#include "game/spells/classes/paladin/PaladinTestHelpers.h"
#include "spells/hooks/AfterCastHook.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/OnProcHook.h"

#include <cmath>
#include <cstddef>
#include <limits>

using namespace PaladinTests;

namespace
{
    // A bare creature placed at (x, y, z) in the world frame of map 0 with the combat reach `extent`.
    void PlaceAt(BareCreature& unit, float x, float y, float z, float extent)
    {
        unit.Place().EnterFrame(Geometry::Frame::World(0, 0), Geometry::Vector3(x, y, z), 0.0f);
        unit.Place().Resize(extent);
    }
}

TEST(PaladinLongArmOfTheLaw_TheFileRegistersNoRowAndTheGameHoldsNoneOfTheTalentsOrItsSpeed)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Paladin::RegisterLongArmOfTheLaw(registry), uint32(0));
    CHECK_EQ(registry.Count(), std::size_t(0));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));

    // The two ranks (87168, 87172), the speed (87173) and Improved Judgement's ranks (87174, 87175) hold no row.
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    for (uint32 spellId : { 87168u, 87172u, 87173u, 87174u, 87175u })
    {
        CHECK(game.Find<AfterCastHook>(spellId) == NULL);
        CHECK(game.Find<CheckProcHook>(spellId) == NULL);
        CHECK(game.Find<OnProcHook>(spellId) == NULL);
    }
}

TEST(PaladinLongArmOfTheLaw_TheCentreDistanceIsThePositionsAndNoCombatReach)
{
    BareCreature paladin;
    paladin.Be(50249, 2);
    BareCreature camel;
    camel.Be(50249, 3);

    // a 3, 4, 12 offset is 13 yards in 3 dimensions; each unit's reach of 5 yards takes 10 off the distance the
    // placement gives (the combat reach), and none off the centres'
    PlaceAt(paladin, 0.0f, 0.0f, 0.0f, 5.0f);
    PlaceAt(camel, 3.0f, 4.0f, 12.0f, 5.0f);
    CHECK_EQ(Paladin::CentreDistance(paladin, camel), 13.0f);
    CHECK_EQ(Paladin::CentreDistance(camel, paladin), 13.0f);
    CHECK_EQ(paladin.Where().DistanceTo(camel.Where()), 3.0f);

    // the same units on a line 20 yards apart, and a unit with itself
    PlaceAt(camel, 20.0f, 0.0f, 0.0f, 5.0f);
    CHECK_EQ(Paladin::CentreDistance(paladin, camel), 20.0f);
    CHECK_EQ(Paladin::CentreDistance(paladin, paladin), 0.0f);
}

TEST(PaladinLongArmOfTheLaw_UnitsOfDifferentFramesOrNoFrameAreNoDistance)
{
    BareCreature paladin;
    paladin.Be(50249, 2);
    BareCreature camel;
    camel.Be(50249, 3);
    PlaceAt(paladin, 0.0f, 0.0f, 0.0f, 0.0f);

    // a camel that has no frame yet, and one on another map
    CHECK(std::isinf(Paladin::CentreDistance(paladin, camel)));
    camel.Place().EnterFrame(Geometry::Frame::World(1, 0), Geometry::Vector3(20.0f, 0.0f, 0.0f), 0.0f);
    CHECK(std::isinf(Paladin::CentreDistance(paladin, camel)));
    CHECK(!Paladin::LongArmReaches(Paladin::CentreDistance(paladin, camel)));
}

TEST(PaladinLongArmOfTheLaw_ATargetFifteenYardsOrFurtherIsReached)
{
    // 87168's and 87172's text: "at or further than 15 yards from you"
    CHECK(Paladin::LongArmReaches(15.0f));
    CHECK(Paladin::LongArmReaches(15.01f));
    CHECK(Paladin::LongArmReaches(20.0f));
    CHECK(Paladin::LongArmReaches(30.0f));
    CHECK(!Paladin::LongArmReaches(14.99f));
    CHECK(!Paladin::LongArmReaches(10.0f));
    CHECK(!Paladin::LongArmReaches(0.0f));
    // a distance that is not a number of yards (units of other frames) reaches none
    CHECK(!Paladin::LongArmReaches(std::numeric_limits<float>::infinity()));
    CHECK(!Paladin::LongArmReaches(std::numeric_limits<float>::quiet_NaN()));
}

TEST(PaladinLongArmOfTheLaw_ThePaladinWithNeitherRankOrNoTargetCastsNothing)
{
    BareCreature paladin;
    paladin.Be(50249, 2);
    BareCreature camel;
    camel.Be(50249, 3);
    PlaceAt(paladin, 0.0f, 0.0f, 0.0f, 0.0f);
    PlaceAt(camel, 20.0f, 0.0f, 0.0f, 0.0f);
    SpellRowStorage storage;

    // a Judgement 20 yards away by a paladin who holds no rank: no 87173
    AfterCastContext distant(paladin, SpellRow(storage, JUDGEMENT), 1, &camel, false, 0.0f, 0.0f, 0.0f, 0);
    Paladin::LongArmOfTheLawAfter(distant);
    CHECK(paladin.Auras().GetSpellAuraHolderMap().empty());

    // a cast that carried no explicit target reads no distance
    AfterCastContext targetless(paladin, SpellRow(storage, JUDGEMENT), 0, NULL, false, 0.0f, 0.0f, 0.0f, 0);
    Paladin::LongArmOfTheLawAfter(targetless);
    CHECK(paladin.Auras().GetSpellAuraHolderMap().empty());
}
