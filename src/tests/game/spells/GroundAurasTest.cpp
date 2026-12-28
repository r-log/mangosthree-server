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

/// Tests of spells/GroundAuras.h: after which removals a ground effect gives a unit in it its aura again, and which
/// resistance keeps a harmful ground off.

#include "support/TestHarness.h"

#include "spells/GroundAuras.h"

TEST(GroundAuras_AGroundPulsesOnceASecondOfItsOwnClock)
{
    uint32 clock = 0;
    CHECK(!Spells::GroundPulses(clock, 400));
    CHECK(!Spells::GroundPulses(clock, 599));
    CHECK(Spells::GroundPulses(clock, 1));
    CHECK_EQ(clock, uint32(0));
    // an update longer than a pulse pulses once and keeps the phase
    CHECK(Spells::GroundPulses(clock, 1250));
    CHECK_EQ(clock, uint32(250));
    CHECK(!Spells::GroundPulses(clock, 749));
    CHECK(Spells::GroundPulses(clock, 1));
}

TEST(GroundAuras_AnAuraTakenOffComesBack)
{
    // a trinket, the Glyph of Polymorph, Cloak of Shadows, an immunity that has ended
    CHECK(Spells::GroundGivesAgain(AURA_REMOVE_BY_DEFAULT));
    CHECK(Spells::GroundGivesAgain(AURA_REMOVE_BY_DISPEL));
    CHECK(Spells::GroundGivesAgain(AURA_REMOVE_BY_CANCEL));
    CHECK(Spells::GroundGivesAgain(AURA_REMOVE_BY_DAMAGE));
    // a unit that comes back to life in the ground, a player who comes back to the world in it
    CHECK(Spells::GroundGivesAgain(AURA_REMOVE_BY_DEATH));
    CHECK(Spells::GroundGivesAgain(AURA_REMOVE_BY_DELETE));
}

TEST(GroundAuras_AReplacedAuraDoesNotPushTheLaterOneOff)
{
    CHECK(!Spells::GroundGivesAgain(AURA_REMOVE_BY_STACK));
}

TEST(GroundAuras_AnAuraThatRanOutIsOver)
{
    CHECK(!Spells::GroundGivesAgain(AURA_REMOVE_BY_EXPIRE));
}

TEST(GroundAuras_CloakOfShadowsKeepsAHarmfulGroundOff)
{
    CHECK(Spells::NoGroundTakesHold(-200));     // Cloak of Shadows 31224
    CHECK(Spells::NoGroundTakesHold(-100));
    CHECK(!Spells::NoGroundTakesHold(-90));     // the creatures' Cloak of Shadows 39666
    CHECK(!Spells::NoGroundTakesHold(0));
}
