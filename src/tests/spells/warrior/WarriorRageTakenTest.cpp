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

/// Tests of the rage a hit pays the unit it lands on (combat/Rage.h, Combat::RageFromDamageTaken): 0.4 rage for each 1%
/// of his maximum health the hit takes, whatever his level, at least 1 rage, 30% more under Berserker Rage, times the
/// server's rage income rate, none for no damage and none for no health; and of the base attack time a swing pays rage
/// by (Combat::SwingBaseTimeMs). Scenarios 1945 and 1946 record the hit on a warrior and on a bear.

#include "TestHarness.h"
#include "Creature.h"
#include "combat/Rage.h"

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

            // His base attack time of a hand, as the update field holds it.
            void BeBaseTime(WeaponAttackType hand, float milliseconds)
            {
                SetFloatValue(UNIT_FIELD_BASEATTACKTIME + hand, milliseconds);
            }
    };

    // The maximum health the examples read: 150000, where 1% is 1500.
    uint32 const MAX_HEALTH = 150000;
}

TEST(WarriorRageTaken_AHitPaysAShareOfHisMaximumHealthAtFourTenthsOfARagePerPercent)
{
    // 400 tenths for the whole of his health: 750 is 0.5% (2 tenths, under the floor), 7500 is 5% (2 rage), 30000 is
    // 20% (8 rage), a hit of all his health 40 rage
    CHECK_EQ(Combat::RageFromDamageTaken(7500, MAX_HEALTH, false, 1.0f), uint32(20));
    CHECK_EQ(Combat::RageFromDamageTaken(30000, MAX_HEALTH, false, 1.0f), uint32(80));
    CHECK_EQ(Combat::RageFromDamageTaken(MAX_HEALTH, MAX_HEALTH, false, 1.0f), uint32(400));
    CHECK_EQ(Combat::RageFromDamageTaken(2 * MAX_HEALTH, MAX_HEALTH, false, 1.0f), uint32(800));

    // the share is of his health, whatever its size: the same fraction of another maximum pays the same
    CHECK_EQ(Combat::RageFromDamageTaken(5000, 100000, false, 1.0f), uint32(20));
    CHECK_EQ(Combat::RageFromDamageTaken(500, 10000, false, 1.0f), uint32(20));

    // rounded to the nearest tenth, a half up: 82 of 1600 is 20.5 tenths, 81 of 1600 is 20.25
    CHECK_EQ(Combat::RageFromDamageTaken(82, 1600, false, 1.0f), uint32(21));
    CHECK_EQ(Combat::RageFromDamageTaken(81, 1600, false, 1.0f), uint32(20));
    CHECK_EQ(Combat::RageFromDamageTaken(87, 1600, false, 1.0f), uint32(22));
}

TEST(WarriorRageTaken_ASmallHitPaysOneRageAtLeast)
{
    // 750 of 150000 is 2 tenths: the floor of 1 rage (10 tenths) pays
    CHECK_EQ(Combat::RageFromDamageTaken(750, MAX_HEALTH, false, 1.0f), uint32(10));
    CHECK_EQ(Combat::RageFromDamageTaken(1, MAX_HEALTH, false, 1.0f), uint32(10));
    // the share that is the floor exactly (10 tenths: 3750 of 150000) and the one past it
    CHECK_EQ(Combat::RageFromDamageTaken(3750, MAX_HEALTH, false, 1.0f), uint32(10));
    CHECK_EQ(Combat::RageFromDamageTaken(4125, MAX_HEALTH, false, 1.0f), uint32(11));
    // the floor is reckoned before the rate
    CHECK_EQ(Combat::RageFromDamageTaken(750, MAX_HEALTH, false, 2.0f), uint32(20));
    CHECK_EQ(Combat::RageFromDamageTaken(750, MAX_HEALTH, false, 0.5f), uint32(5));
}

TEST(WarriorRageTaken_BerserkerRageAddsThirtyPercentOfTheShareBeforeTheFloor)
{
    // 7500 of 150000 is 20 tenths, 26 with Berserker Rage
    CHECK_EQ(Combat::RageFromDamageTaken(7500, MAX_HEALTH, true, 1.0f), uint32(26));
    CHECK_EQ(Combat::RageFromDamageTaken(30000, MAX_HEALTH, true, 1.0f), uint32(104));
    // a hit under the floor stays at the floor
    CHECK_EQ(Combat::RageFromDamageTaken(750, MAX_HEALTH, true, 1.0f), uint32(10));
    // 1.3 is the factor, not 1.29: 82 of 1600 is 20.5 tenths, 26.65 with it
    CHECK_EQ(Combat::RageFromDamageTaken(82, 1600, true, 1.0f), uint32(27));
}

TEST(WarriorRageTaken_TheIncomeRateScalesTheWholeTenthsLast)
{
    CHECK_EQ(Combat::RageFromDamageTaken(7500, MAX_HEALTH, false, 2.0f), uint32(40));
    CHECK_EQ(Combat::RageFromDamageTaken(7500, MAX_HEALTH, false, 1.5f), uint32(30));
    // the product falls to the whole tenth: 21 tenths at 1.5 is 31.5
    CHECK_EQ(Combat::RageFromDamageTaken(82, 1600, false, 1.5f), uint32(31));
    CHECK_EQ(Combat::RageFromDamageTaken(7500, MAX_HEALTH, false, 0.5f), uint32(10));
    CHECK_EQ(Combat::RageFromDamageTaken(7500, MAX_HEALTH, true, 2.0f), uint32(52));
}

TEST(WarriorRageTaken_NoDamageNoHealthOrNoRateIsNoRage)
{
    CHECK_EQ(Combat::RageFromDamageTaken(0, MAX_HEALTH, false, 1.0f), uint32(0));
    CHECK_EQ(Combat::RageFromDamageTaken(0, MAX_HEALTH, true, 1.0f), uint32(0));
    CHECK_EQ(Combat::RageFromDamageTaken(7500, 0, false, 1.0f), uint32(0));
    CHECK_EQ(Combat::RageFromDamageTaken(7500, 0, true, 1.0f), uint32(0));
    CHECK_EQ(Combat::RageFromDamageTaken(7500, MAX_HEALTH, false, 0.0f), uint32(0));
    CHECK_EQ(Combat::RageFromDamageTaken(7500, MAX_HEALTH, false, -1.0f), uint32(0));
}

TEST(WarriorRageTaken_AHugeHitOrRateStaysInAWord)
{
    // a hit of 4 billion on 1 health and a rate of a billion do not wrap: the result is held at a billion tenths, far
    // above a rage bar
    CHECK_EQ(Combat::RageFromDamageTaken(4000000000u, 1, true, 1.0f), uint32(1000000000));
    CHECK_EQ(Combat::RageFromDamageTaken(7500, MAX_HEALTH, false, 1.0e9f), uint32(1000000000));
}

TEST(WarriorRageTaken_TheSwingsBaseTimeIsTheBaseFieldOverTheAttackSpeedPercentToTheMillisecond)
{
    BareCreature unit;
    unit.BeBaseTime(BASE_ATTACK, 3600.0f);
    unit.BeBaseTime(OFF_ATTACK, 1500.0f);
    unit.BeBaseTime(RANGED_ATTACK, 2500.0f);
    CHECK_EQ(Combat::SwingBaseTimeMs(unit, BASE_ATTACK), uint32(3600));
    CHECK_EQ(Combat::SwingBaseTimeMs(unit, OFF_ATTACK), uint32(1500));
    CHECK_EQ(Combat::SwingBaseTimeMs(unit, RANGED_ATTACK), uint32(2500));

    // under haste the field holds the shortened time and the percent the speed-up: the weapon's own time comes back
    unit.m_modAttackSpeedPct[BASE_ATTACK] = 1.2f;
    unit.BeBaseTime(BASE_ATTACK, 3000.0f);
    CHECK_EQ(Combat::SwingBaseTimeMs(unit, BASE_ATTACK), uint32(2500));
    CHECK_EQ(Combat::SwingBaseTimeMs(unit, OFF_ATTACK), uint32(1500));
}
