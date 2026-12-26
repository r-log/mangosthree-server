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
#include "entities/creature/Pet.h"
#include "entities/unit/UnitAuras.h"
#include "spells/classes/druid/pets/Treant.h"
#include "spells/handlers/SpellHandlerRegistry.h"

/**
 * @file DruidTreantTest.cpp
 * @brief Force of Nature's treants (spells/classes/druid/pets/Treant.cpp): their health and attack power, and the swing
 * part of the guardian's numbers, which a change of the druid's spell power writes anew.
 */

namespace
{
    /// A guardian with its update fields allocated and no world, map, template or AI.
    class BarePet : public Pet
    {
        public:
            BarePet() : Pet(GUARDIAN_PET)
            {
                _InitValues();
            }

            ~BarePet()
            {
                Auras().GetSpellAuraHolderMap().clear();
                delete[] m_uint32Values;
                m_uint32Values = NULL;
            }
    };

    /// The guardian AI's protected writer of the swing.
    struct SwingWriter : Shared::AssistGuardianAI
    {
        using Shared::AssistGuardianAI::ApplySwing;
    };
}

TEST(DruidTreant_AttackPowerFollowsTheSpellPower)
{
    CHECK_EQ(Druid::TreantAttackPower(8000, 85), int32(5492));
    CHECK_EQ(Druid::TreantAttackPower(10000, 85), int32(6632));
    CHECK_EQ(Druid::TreantAttackPower(0, 85), int32(932));
    CHECK_EQ(Druid::TreantAttackPower(1000, 40), int32(1009));          // 932 by 40 / 85, the share whole
}

TEST(DruidTreant_HealthByLevel)
{
    CHECK_EQ(Druid::TreantHealth(85), uint32(23416));
    CHECK_EQ(Druid::TreantHealth(40), uint32(11019));
}

TEST(DruidTreant_TheNumbers)
{
    Shared::GuardianNumbers const numbers = Druid::TreantNumbers(8000, 85);
    CHECK_EQ(numbers.health, uint32(23416));
    CHECK_EQ(numbers.mana, uint32(0));
    CHECK_EQ(numbers.weaponMin, 580.0f);
    CHECK_EQ(numbers.weaponMax, 580.0f);
    CHECK_EQ(numbers.swingMs, uint32(1724));
    CHECK_EQ(numbers.attackPower, int32(5492));
}

TEST(DruidTreant_TheSwingLeavesTheHealthAlone)
{
    BarePet treant;
    treant.SetMaxHealth(1000);
    treant.SetHealth(400);
    SwingWriter::ApplySwing(treant, Druid::TreantNumbers(8000, 85));
    CHECK_EQ(treant.GetHealth(), uint32(400));
    CHECK_EQ(treant.GetMaxHealth(), uint32(1000));
    CHECK_EQ(treant.GetInt32Value(UNIT_FIELD_ATTACK_POWER), int32(5492));
    CHECK_EQ(treant.GetWeaponDamageRange(BASE_ATTACK, MINDAMAGE), 580.0f);
}

TEST(DruidTreant_RegistersNoRow)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Druid::RegisterTreant(registry), uint32(0));
    CHECK_EQ(registry.Count(), std::size_t(0));
}
