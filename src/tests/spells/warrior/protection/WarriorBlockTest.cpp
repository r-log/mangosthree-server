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

/// Tests of what a block takes of a hit (combat/Block.h): Combat::BlockedAmount, the share of the hit a block stops
/// rounded half up (the retail 4.3.4 capture of 2012-05-28: 124.5 of 415 read 125, 656 of 2186),
/// Combat::ShieldBlockExcess, the part of the four chances above 100, and Combat::CriticalBlockChance of a unit that
/// has no critical block aura and no Shield Block. Scenarios 1947 to 1949 record the blocks of a staged warrior.

#include "support/TestHarness.h"
#include "entities/creature/Creature.h"
#include "combat/Block.h"
#include "entities/unit/UnitAuras.h"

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
                Auras().GetSpellAuraHolderMap().clear();
                delete[] m_uint32Values;
                m_uint32Values = NULL;
            }
    };

    // A block stops 30% of the hit (BASE_BLOCK_DAMAGE_PERCENT).
    float const BLOCK_PERCENT = 30.0f;
}

TEST(WarriorBlock_ABlockStopsItsPercentOfTheHitRoundedToTheNearestPointAHalfUp)
{
    // the retail capture's blocks: 2186 -> 656 (655.8), 415 -> 125 (124.5)
    CHECK_EQ(Combat::BlockedAmount(2186, BLOCK_PERCENT), uint32(656));
    CHECK_EQ(Combat::BlockedAmount(415, BLOCK_PERCENT), uint32(125));
    // 655.5 goes up, 655.2 stays
    CHECK_EQ(Combat::BlockedAmount(2185, BLOCK_PERCENT), uint32(656));
    CHECK_EQ(Combat::BlockedAmount(2184, BLOCK_PERCENT), uint32(655));
    // the points below the first whole one: 0.3, 0.6, 0.9, 1.2, 1.5 round to 0, 1, 1, 1, 2
    CHECK_EQ(Combat::BlockedAmount(1, BLOCK_PERCENT), uint32(0));
    CHECK_EQ(Combat::BlockedAmount(2, BLOCK_PERCENT), uint32(1));
    CHECK_EQ(Combat::BlockedAmount(3, BLOCK_PERCENT), uint32(1));
    CHECK_EQ(Combat::BlockedAmount(4, BLOCK_PERCENT), uint32(1));
    CHECK_EQ(Combat::BlockedAmount(5, BLOCK_PERCENT), uint32(2));
}

TEST(WarriorBlock_ABlockOfAnotherPercentAndTheEdgesOfTheAmount)
{
    // a block value of 36 (Shield Mastery's) and of 100
    CHECK_EQ(Combat::BlockedAmount(1000, 36.0f), uint32(360));
    CHECK_EQ(Combat::BlockedAmount(1000, 100.0f), uint32(1000));
    // no damage and no percent block nothing; a negative percent is no percent
    CHECK_EQ(Combat::BlockedAmount(0, BLOCK_PERCENT), uint32(0));
    CHECK_EQ(Combat::BlockedAmount(2186, 0.0f), uint32(0));
    CHECK_EQ(Combat::BlockedAmount(2186, -10.0f), uint32(0));
    // a very large hit is held at what a 32-bit amount holds
    CHECK_EQ(Combat::BlockedAmount(4294967295u, 200.0f), uint32(4294967295u));
    CHECK_EQ(Combat::BlockedAmount(4000000000u, 100.0f), uint32(4000000000u));
}

TEST(WarriorBlock_TheExcessIsThePartOfTheFourChancesAboveOneHundred)
{
    // miss, dodge, parry and block: 5 + 20 + 20 + 70 is 115, 15 over
    CHECK_EQ(Combat::ShieldBlockExcess(5.0f, 20.0f, 20.0f, 70.0f), 15.0f);
    // 5 + 10 + 10 + 50 is 75: nothing over
    CHECK_EQ(Combat::ShieldBlockExcess(5.0f, 10.0f, 10.0f, 50.0f), 0.0f);
    // exactly 100 is not over
    CHECK_EQ(Combat::ShieldBlockExcess(5.0f, 15.0f, 20.0f, 60.0f), 0.0f);
    // fractions count: 5.5 + 20.25 + 20.25 + 70 is 116
    CHECK_EQ(Combat::ShieldBlockExcess(5.5f, 20.25f, 20.25f, 70.0f), 16.0f);
    // no chance at all, and a negative chance beside the others
    CHECK_EQ(Combat::ShieldBlockExcess(0.0f, 0.0f, 0.0f, 0.0f), 0.0f);
    CHECK_EQ(Combat::ShieldBlockExcess(-5.0f, 40.0f, 40.0f, 30.0f), 5.0f);
}

TEST(WarriorBlock_AUnitWithNoCriticalBlockAuraAndNoShieldBlockHasNoCriticalBlockChance)
{
    BareCreature victim;
    BareCreature attacker;
    CHECK_EQ(Combat::CriticalBlockChance(victim, attacker), int32(0));
}
