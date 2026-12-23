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

/// Tests of warrior/protection/Shockwave.cpp: its effect-value row on Shockwave (46968) and the five creature copies,
/// in the game's table and the golden too; the damage (the percent of attack power, the fraction cut off: 7500 of
/// 10000 at 75 percent); the row run on a bare unit at the effects that do not reach the percent's own reckoning (the
/// stun and the dummy effect leave the value alone); and the rule of the engine's cone for the spells that aim at the
/// enemies in front of the caster (spells/pipeline/SpellTargeting.cpp, the client's target 104): the angle the
/// spell's client data names (90 degrees for Shockwave, Cone of Cold, Dragon's Breath and Typhoon) keeps the units
/// that far off either side of his facing and drops the ones beyond, a spell with no angle keeps the 30 degree fill
/// (15 degrees either side). The school damage effect's own value (the percent the dummy effect holds as a cast
/// reckons it) needs the spell's records: scenario 1973 records the damage at two attack powers, the cone, the stun
/// and the cooldown.

#include "support/TestHarness.h"
#include "support/SpellHandlerGolden.h"
#include "game/spells/classes/warrior/WarriorTestHelpers.h"
#include "spells/classes/warrior/protection/Shockwave.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/data/SpellMgr.h"
#include "entities/creature/Creature.h"
#include "Geometry/Placement.h"
#include "spells/hooks/EffectValueHook.h"

#include <cmath>
#include <cstddef>
#include <utility>

namespace
{
    // A creature with its update fields allocated and no world, map, template or AI.
    class BareCreature : public Creature
    {
        public:
            BareCreature()
            {
                _InitValues();
            }

            ~BareCreature()
            {
                delete[] m_uint32Values;
                m_uint32Values = NULL;
            }
    };

    struct SpellRowStorage
    {
        alignas(SpellEntry) unsigned char bytes[sizeof(SpellEntry)];
    };

    // A Spell.dbc row with only its id, which the context names; it is not in the spell store.
    SpellEntry const& SpellRow(SpellRowStorage& storage, uint32 spellId)
    {
        for (unsigned char& byte : storage.bytes)
        {
            byte = 0;
        }
        SpellEntry* row = reinterpret_cast<SpellEntry*>(storage.bytes);
        row->ID = spellId;
        return *row;
    }

    float const RADIANS_PER_DEGREE = Geometry::pif() / 180.0f;

    // The caster at the origin facing +x and a unit `distance` yards away `degrees` off his facing, left positive, on
    // the same map; the cone rule of SetTargetMap for target 104: with an angle (coneDegrees) the arc is that angle,
    // without one (0) it is the 30 degrees of the old fill.
    bool ConeKeeps(float coneDegrees, float degrees, float distance = 4.0f, float radius = 10.0f)
    {
        Geometry::Placement caster(0.0f);
        caster.EnterFrame(Geometry::Frame::World(0, 0), Geometry::Vector3(0.0f, 0.0f, 0.0f), 0.0f);
        Geometry::Placement unit(0.0f);
        float const turn = degrees * RADIANS_PER_DEGREE;
        unit.EnterFrame(Geometry::Frame::World(0, 0),
                        Geometry::Vector3(distance * std::cos(turn), distance * std::sin(turn), 0.0f), 0.0f);
        float const arc = coneDegrees > 0.0f ? coneDegrees * RADIANS_PER_DEGREE : Geometry::pif() / 6.0f;
        return caster.IsInFront(unit, radius, arc);
    }
}

TEST(WarriorShockwave_TheFileHoldsSixEffectValueRowsInTheGame)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Warrior::RegisterShockwave(registry), uint32(6));
    CHECK_EQ(registry.Count(), std::size_t(6));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(EffectValueHook::Key), std::size_t(6));
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(registry.Find<EffectValueHook>(Warrior::SHOCKWAVE) != NULL);
    CHECK(game.Find<EffectValueHook>(Warrior::SHOCKWAVE) == registry.Find<EffectValueHook>(Warrior::SHOCKWAVE));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(EffectValueHook::Key), Warrior::SHOCKWAVE)));
    CHECK_EQ(Warrior::SHOCKWAVE, uint32(46968));
    // the creature copies: Shockwave 79872, 83370 and 99610, Flame Blast 84165 and 91313
    for (uint32 const copy : Warrior::SHOCKWAVE_CREATURE_COPIES)
    {
        CHECK(registry.Find<EffectValueHook>(copy) != NULL);
        CHECK(game.Find<EffectValueHook>(copy) == registry.Find<EffectValueHook>(copy));
        CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(EffectValueHook::Key), copy)));
    }
    CHECK_EQ(Warrior::SHOCKWAVE_CREATURE_COPIES[0], uint32(79872));
    CHECK_EQ(Warrior::SHOCKWAVE_CREATURE_COPIES[4], uint32(99610));
}

TEST(WarriorShockwave_TheValueIsThePercentOfAttackPowerWithTheFractionCutOff)
{
    // the third effect's 75 over a hundred of attack power
    CHECK_EQ(Warrior::ShockwaveValue(75, 10000.0f), int32(7500));
    CHECK_EQ(Warrior::ShockwaveValue(75, 100.0f), int32(75));
    // the fraction is cut off: 925.875
    CHECK_EQ(Warrior::ShockwaveValue(75, 1234.5f), int32(925));
    // a creature copy adds to the base of its own school damage: a 38 on a base of 50 with 1000 attack power
    CHECK_EQ(int32(50) + Warrior::ShockwaveValue(38, 1000.0f), int32(430));
    // no percent or no attack power: nothing
    CHECK_EQ(Warrior::ShockwaveValue(0, 10000.0f), int32(0));
    CHECK_EQ(Warrior::ShockwaveValue(-75, 10000.0f), int32(0));
    CHECK_EQ(Warrior::ShockwaveValue(75, 0.0f), int32(0));
    CHECK_EQ(Warrior::ShockwaveValue(75, -5.0f), int32(0));
}

TEST(WarriorShockwave_TheRowLeavesTheStunAndTheDummyEffectAlone)
{
    SpellHandlerRegistry registry;
    Warrior::RegisterShockwave(registry);
    BareCreature caster;
    BareCreature target;
    caster.SetInt32Value(UNIT_FIELD_ATTACK_POWER, 10000);
    SpellRowStorage row;

    // the stun (effect 0) and the dummy effect (effect 2) carry no damage: Continue, the value as it was
    for (SpellEffectIndex effect : { EFFECT_INDEX_0, EFFECT_INDEX_2 })
    {
        int32 value = 75;
        EffectValueContext context(caster, &target, SpellRow(row, Warrior::SHOCKWAVE), effect, value);
        SpellHandlerOutcome<void> outcome = registry.Dispatch<EffectValueHook>(Warrior::SHOCKWAVE, context);
        CHECK(outcome.IsContinue());
        CHECK(!outcome.IsReturn());
        CHECK_EQ(value, int32(75));
    }
}

TEST(WarriorShockwave_ANinetyDegreeConeKeepsFortyDegreesOffTheAxisAndDropsFortySix)
{
    // 90 degrees: 45 either side of his facing
    CHECK(ConeKeeps(90.0f, 0.0f));
    CHECK(ConeKeeps(90.0f, 40.0f));
    CHECK(ConeKeeps(90.0f, -40.0f));
    CHECK(!ConeKeeps(90.0f, 46.0f));
    CHECK(!ConeKeeps(90.0f, -46.0f));
    CHECK(!ConeKeeps(90.0f, 80.0f));
    CHECK(!ConeKeeps(90.0f, 180.0f));
    // a unit beyond the radius is dropped whatever its angle
    CHECK(!ConeKeeps(90.0f, 0.0f, 11.0f, 10.0f));
    // 180 degrees: the half plane in front of him
    CHECK(ConeKeeps(180.0f, 80.0f));
    CHECK(!ConeKeeps(180.0f, 100.0f));
}

TEST(WarriorShockwave_NoAngleKeepsTheThirtyDegreeFillAndDropsSixteen)
{
    // 30 degrees: 15 either side of his facing
    CHECK(ConeKeeps(0.0f, 0.0f));
    CHECK(ConeKeeps(0.0f, 14.0f));
    CHECK(ConeKeeps(0.0f, -14.0f));
    CHECK(!ConeKeeps(0.0f, 16.0f));
    CHECK(!ConeKeeps(0.0f, -16.0f));
    CHECK(!ConeKeeps(0.0f, 40.0f));
}
