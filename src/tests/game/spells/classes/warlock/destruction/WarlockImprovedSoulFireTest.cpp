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

/// Tests of the leaves of the warlock's improved soul fire (destruction/ImprovedSoulFire.cpp).

#include "support/TestHarness.h"
#include "game/spells/classes/warlock/WarlockTestHelpers.h"

using namespace WarlockTests;

TEST(WarlockDestructionProcs_ImprovedSoulFireAndSoulLeechFailForAnAuraThatHoldsNoValue)
{
    // An aura whose value is 0 or less casts nothing and fails; the row answers before it asks the world for anything.
    BareCreatureLeavingAuras owner;
    for (uint32 spellId : { IMPROVED_SOUL_FIRE_RANK_1, IMPROVED_SOUL_FIRE_RANK_2, SOUL_LEECH_RANK_1, SOUL_LEECH_RANK_2 })
    {
        CHECK(OnProc(spellId, owner, &owner, EFFECT_INDEX_0, 6353, 0) == SPELL_AURA_PROC_FAILED);
        CHECK(OnProc(spellId, owner, &owner, EFFECT_INDEX_0, 6353, -4) == SPELL_AURA_PROC_FAILED);
    }
}
