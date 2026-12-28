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

/// Tests of spells/pipeline/MovementRules.cpp: which casts and channels a player's movement keeps from beginning and
/// which it ends, over the attribute words and the SpellInterrupts rows the 4.3.4 client has for these spells.

#include "support/TestHarness.h"
#include "data/dbc/DBCStructure.h"
#include "movement/MovementInfo.h"
#include "spells/pipeline/MovementRules.h"

namespace
{
    struct SpellRowStorage
    {
        alignas(SpellEntry) unsigned char bytes[sizeof(SpellEntry)];
    };

    // A bare Spell.dbc row with these AttributesEx and AttributesEx2 words; it is not in the store.
    SpellEntry const& Words(SpellRowStorage& storage, uint32 attributesEx, uint32 attributesEx2)
    {
        for (unsigned char& byte : storage.bytes)
        {
            byte = 0;
        }
        SpellEntry* row = reinterpret_cast<SpellEntry*>(storage.bytes);
        row->AttributesEx = attributesEx;
        row->AttributesExB = attributesEx2;
        return *row;
    }

    // SpellInterrupts rows: aura, aura's second word, channel, channel's second word, cast
    SpellInterruptsEntry const kCastRow = { 0, 0, 0, 0, 0xF };                // Fireball 133, Scorch 2948, Steady Shot 56641
    SpellInterruptsEntry const kSlam = { 0, 0, 0, 0, 0xC };                   // Slam 1464
    SpellInterruptsEntry const kShot = { 0, 0, 0, 0, 0xE };                   // Aimed Shot! 82928
    SpellInterruptsEntry const kFeignDeath = { 0x3C3C, 0, 0, 0, 0xF };        // Feign Death 5384
    SpellInterruptsEntry const kFrostfireBolt = { 0x480000, 0, 0, 0, 0xF };   // Frostfire Bolt 44614
    SpellInterruptsEntry const kBlizzard = { 0, 0, 0x7C2C, 0, 0xF };          // Blizzard 10
    SpellInterruptsEntry const kArmyOfTheDead = { 0, 0, 0x3C0C, 0, 0 };       // Army of the Dead 42650
    SpellInterruptsEntry const kPossess = { 0, 0, 0x7C34, 0, 0 };             // Possess 19832: ends as its caster turns
    SpellInterruptsEntry const kPin = { 0, 0, 0, 0, 0 };                      // Pin 50245
}

TEST(MovementRules_StepsAFallAndSwimmingUpOrDownMoveAUnitARootAndATurnDoNot)
{
    for (uint32 flag : { MOVEFLAG_FORWARD, MOVEFLAG_BACKWARD, MOVEFLAG_STRAFE_LEFT, MOVEFLAG_STRAFE_RIGHT, MOVEFLAG_FALLING,
                         MOVEFLAG_ASCENDING, MOVEFLAG_DESCENDING })
    {
        CHECK(Spells::GoesSomewhere(flag));
        CHECK(Spells::GoesSomewhere(flag | MOVEFLAG_WALK_MODE));
    }
    CHECK(!Spells::GoesSomewhere(MOVEFLAG_NONE));
    CHECK(!Spells::GoesSomewhere(MOVEFLAG_ROOT));
    CHECK(!Spells::GoesSomewhere(MOVEFLAG_TURN_LEFT | MOVEFLAG_TURN_RIGHT | MOVEFLAG_PITCH_UP | MOVEFLAG_PITCH_DOWN));
    CHECK(!Spells::GoesSomewhere(MOVEFLAG_CAN_FLY | MOVEFLAG_FLYING | MOVEFLAG_HOVER | MOVEFLAG_SWIMMING));
}

TEST(MovementRules_ACastWithACastTimeDoesNotBeginOnTheMoveAndAnInstantDoes)
{
    SpellRowStorage storage;
    SpellEntry const& cast = Words(storage, 0, 0);
    CHECK(Spells::MovementEndsCast(cast, &kCastRow, 2500));
    CHECK(Spells::MovementForbidsCast(cast, &kCastRow, 2500));
    // Presence of Mind and Nature's Swiftness leave no cast time
    CHECK(!Spells::MovementEndsCast(cast, &kCastRow, 0));
    CHECK(!Spells::MovementForbidsCast(cast, &kCastRow, 0));
    CHECK(!Spells::MovementForbidsCast(cast, &kFrostfireBolt, 0));
    // a cast its row lets move, whatever its cast time
    CHECK(!Spells::MovementForbidsCast(cast, &kSlam, 1500));
    CHECK(!Spells::MovementForbidsCast(cast, &kShot, 2400));
    CHECK(!Spells::MovementForbidsCast(cast, NULL, 1500));
}

TEST(MovementRules_AnInstantWhoseAuraEndsOnTheMoveDoesNotBeginThere)
{
    SpellRowStorage storage;
    CHECK(Spells::MovementForbidsCast(Words(storage, 0x60400, 0), &kFeignDeath, 0));
}

TEST(MovementRules_AnAutoRepeatingShotIsNotHeldHere)
{
    SpellRowStorage storage;
    // Shoot 5019
    CHECK(!Spells::MovementEndsCast(Words(storage, 0, 0x20), &kCastRow, 500));
    CHECK(!Spells::MovementForbidsCast(Words(storage, 0, 0x20), &kCastRow, 500));
}

TEST(MovementRules_AChannelGoesByItsOwnFlags)
{
    SpellRowStorage storage;
    SpellEntry const& channel = Words(storage, 0x4, 0);
    // instant to begin, so only the channel's flags hold them
    CHECK(Spells::MovementEndsChannel(&kBlizzard));
    CHECK(Spells::MovementForbidsCast(channel, &kBlizzard, 0));
    CHECK(Spells::MovementEndsChannel(&kArmyOfTheDead));
    CHECK(Spells::MovementForbidsCast(channel, &kArmyOfTheDead, 0));
    CHECK(Spells::MovementForbidsCast(Words(storage, 0x40, 0), &kArmyOfTheDead, 0));
    // a turn ends it: it does not begin on the move, but a step does not end it
    CHECK(!Spells::MovementEndsChannel(&kPossess));
    CHECK(Spells::MovementForbidsCast(channel, &kPossess, 0));
    CHECK(!Spells::MovementEndsChannel(&kPin));
    CHECK(!Spells::MovementForbidsCast(channel, &kPin, 0));
    CHECK(!Spells::MovementEndsChannel(NULL));
    // the flags of a channel say nothing of a spell that does not channel (Shoot 5019 has some)
    CHECK(!Spells::MovementForbidsCast(Words(storage, 0, 0), &kArmyOfTheDead, 0));
}

TEST(MovementRules_AFallAStandingChannelAndAFlyingMountAreRefusedAsTheirRowsSay)
{
    SpellRowStorage storage;
    SpellInterruptsEntry const falls = { 0, 0x1, 0, 0, 0xF };       // an instant that a fall ends
    SpellInterruptsEntry const channel = { 0, 0, 0, 0x5, 0 };       // a channel a fall ends, begun on the move
    SpellEntry const& instant = Words(storage, 0, 0);
    CHECK_EQ(Spells::MovementCastRefusal(instant, &falls, 0, MOVEFLAG_FALLING, false), SPELL_FAILED_FALLING);
    CHECK_EQ(Spells::MovementCastRefusal(instant, &falls, 0, MOVEFLAG_FORWARD, false), SPELL_CAST_OK);
    CHECK_EQ(Spells::MovementCastRefusal(instant, &kCastRow, 2500, MOVEFLAG_FALLING, false), SPELL_FAILED_MOVING);
    CHECK_EQ(Spells::MovementCastRefusal(instant, &kCastRow, 2500, MOVEFLAG_FLYING, true), SPELL_FAILED_MOVING);
    CHECK_EQ(Spells::MovementCastRefusal(instant, &kCastRow, 2500, MOVEFLAG_NONE, false), SPELL_CAST_OK);
    SpellRowStorage channelStorage;
    SpellEntry const& channeled = Words(channelStorage, SPELL_ATTR_EX_CHANNELED_1, 0);
    CHECK_EQ(Spells::MovementCastRefusal(channeled, &channel, 0, MOVEFLAG_NONE, false), SPELL_FAILED_BY_NOT_MOVING);
    CHECK_EQ(Spells::MovementCastRefusal(channeled, &channel, 0, MOVEFLAG_FALLING, false), SPELL_FAILED_FALLING);
}
