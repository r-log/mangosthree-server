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

#include "support/TestHarness.h"

#include "Auth/BigNumber.h"
#include "entities/creature/Creature.h"
#include "data/dbc/DBCStores.h"
#include "entities/player/Player.h"
#include "session/WorldSession.h"
#include "data/stores/ServerSpellStore.h"
#include "spells/auras/SpellAuras.h"
#include "spells/data/SpellMgr.h"
#include "spells/data/tables/MovementTables.h"

#include <algorithm>
#include <cstddef>
#include <vector>

TEST(SpellTables_ChargeInterceptAndIntervenePullAtTwentyEightYardsASecondAndNoOtherSpellDoes)
{
    // The retail splines of 83 Charges run 22.9 to 28.1 yards a second, the median 27.7 on the path length: 28.
    CHECK_EQ(Spells::ChargeSpeed(100), 28.0f);      // Charge
    CHECK_EQ(Spells::ChargeSpeed(20252), 28.0f);    // Intercept
    CHECK_EQ(Spells::ChargeSpeed(3411), 28.0f);     // Intervene

    // Intercept's stun, Charge's own two casts, Feral Charge, the Heroic Leap pair and no spell: none, so the charge
    // effect keeps its 24.
    for (uint32 spellId : { 20253u, 7922u, 109128u, 16979u, 49376u, 6544u, 52174u, 0u })
    {
        CHECK_EQ(Spells::ChargeSpeed(spellId), 0.0f);
    }
}

TEST(SpellTables_HeroicLeapFliesFiftyYardsASecondOnItsOwnHeightsAndLeapOfFaithOnTheNaturalArc)
{
    CHECK_EQ(Spells::JumpSpeed(6544), 50.0f);
    CHECK(!Spells::JumpFliesNaturalArc(6544));
    CHECK(Spells::JumpFliesFloorBow(6544));
    CHECK_EQ(Spells::JumpSpeed(92832), 50.0f);
    CHECK(Spells::JumpFliesNaturalArc(92832));
    CHECK(!Spells::JumpFliesFloorBow(92832));
    CHECK_EQ(Spells::JumpSpeed(91809), 50.0f);      // the ghoul's Leap, as Leap of Faith's jump
    CHECK(Spells::JumpFliesNaturalArc(91809));
    CHECK(Spells::JumpMovesRooted(92832));
    CHECK(!Spells::JumpMovesRooted(91809));
    CHECK(!Spells::JumpMovesRooted(6544));
    CHECK(!Spells::JumpFliesFloorBow(91809));

    // A spell the table does not hold has no speed and no natural arc.
    for (uint32 spellId : { 52174u, 100u, 0u })
    {
        CHECK_EQ(Spells::JumpSpeed(spellId), 0.0f);
        CHECK(!Spells::JumpFliesNaturalArc(spellId));
        CHECK(!Spells::JumpFliesFloorBow(spellId));
    }
}
