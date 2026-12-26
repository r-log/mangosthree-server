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

/// Tests of the signed powers (entities/unit/PowerAmount.h): when a power has reached an amount of aura 328, and the
/// floor each power has in Unit::SetPower and Unit::ModifyPower. Only Eclipse goes below 0; every other power stops at
/// 0 as before. The units are bare creatures (update fields allocated; no world, map or AI) of the druid's class, whose
/// first power field is mapped to the power under test for the length of the test.

#include "support/TestHarness.h"
#include "entities/unit/PowerAmount.h"
#include "entities/creature/Creature.h"
#include "data/dbc/DBCStores.h"

namespace
{
    class PowerUnit : public Creature
    {
        public:
            PowerUnit() : Creature(CREATURE_SUBTYPE_GENERIC)
            {
                _InitValues();
                SetByteValue(UNIT_FIELD_BYTES_0, 1, CLASS_DRUID);
            }

            ~PowerUnit()
            {
                delete[] m_uint32Values;
                m_uint32Values = NULL;
            }
    };

    // The druid's first stored power is `power` while this lives; the client's mapping comes back afterwards.
    class FirstPower
    {
        public:
            explicit FirstPower(Powers power)
                : m_power(power), m_index(sChrClassXPowerTypesStore[CLASS_DRUID][power]),
                  m_type(sChrClassXPowerIndexStore[CLASS_DRUID][0])
            {
                sChrClassXPowerTypesStore[CLASS_DRUID][power] = 0;
                sChrClassXPowerIndexStore[CLASS_DRUID][0] = power;
            }

            ~FirstPower()
            {
                sChrClassXPowerTypesStore[CLASS_DRUID][m_power] = m_index;
                sChrClassXPowerIndexStore[CLASS_DRUID][0] = m_type;
            }

        private:
            Powers m_power;
            uint32 m_index;
            uint32 m_type;
    };
}

TEST(PowerAmount_AnAmountIsReachedFromItsOwnSideOfIt)
{
    CHECK(ReachesPowerAmount(99, 100, 100));
    CHECK(!ReachesPowerAmount(100, 100, 100));
    CHECK(ReachesPowerAmount(85, 100, 100));
    CHECK(!ReachesPowerAmount(60, 99, 100));
    CHECK(ReachesPowerAmount(-99, -100, -100));
    CHECK(ReachesPowerAmount(0, -100, -100));
    CHECK(ReachesPowerAmount(100, -100, -100));
    CHECK(!ReachesPowerAmount(-100, -100, -100));
    CHECK(!ReachesPowerAmount(100, -100, 100));
    CHECK(!ReachesPowerAmount(0, 0, 0));
}

TEST(PowerAmount_OnlyTheEclipseBarGoesBelowZero)
{
    for (uint32 i = 0; i < MAX_POWERS; ++i)
    {
        Powers const power = Powers(i);
        FirstPower const mapped(power);
        PowerUnit unit;
        int32 const least = power == POWER_ECLIPSE ? -100 : 0;
        unit.SetMaxPower(power, 100);
        CHECK_EQ(LeastPower(unit, power), least);

        unit.SetPower(power, 40);
        CHECK_EQ(SignedPower(unit, power), int32(40));
        unit.SetPower(power, 150);
        CHECK_EQ(SignedPower(unit, power), int32(100));
        unit.SetPower(power, -5);
        CHECK_EQ(SignedPower(unit, power), least ? int32(-5) : int32(0));
        unit.SetPower(power, -150);
        CHECK_EQ(SignedPower(unit, power), least);

        unit.SetPower(power, 40);
        CHECK_EQ(unit.ModifyPower(power, -30), int32(-30));
        CHECK_EQ(SignedPower(unit, power), int32(10));
        CHECK_EQ(unit.ModifyPower(power, -1000), least - 10);
        CHECK_EQ(SignedPower(unit, power), least);
        CHECK_EQ(unit.ModifyPower(power, 1000), 100 - least);
        CHECK_EQ(SignedPower(unit, power), int32(100));
    }
}

TEST(PowerAmount_AUnitWithoutThePowerHoldsNone)
{
    PowerUnit unit;
    FirstPower const mapped(POWER_MANA);
    uint32 const index = sChrClassXPowerTypesStore[CLASS_DRUID][POWER_ECLIPSE];
    sChrClassXPowerTypesStore[CLASS_DRUID][POWER_ECLIPSE] = INVALID_POWER_INDEX;

    CHECK_EQ(LeastPower(unit, POWER_ECLIPSE), int32(0));
    EmptyPower(unit, POWER_ECLIPSE);
    CHECK_EQ(SignedPower(unit, POWER_ECLIPSE), int32(0));

    sChrClassXPowerTypesStore[CLASS_DRUID][POWER_ECLIPSE] = index;
}
