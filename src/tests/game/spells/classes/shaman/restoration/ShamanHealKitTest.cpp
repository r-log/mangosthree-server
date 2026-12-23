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

/// Tests of the heal kit's one leaf the scenario cannot read from outside: the critical heal at twice the non-critical
/// one (Combat::SpellCriticalHealingBonus, which UnitCombat::SpellCriticalHealingBonus calls with the healer's product
/// of SPELL_AURA_MOD_CRITICAL_HEALING_AMOUNT: 1 with no aura). The kit itself (the heals' bands, costs and casting
/// times, Riptide's ticks, Unleash Life, Purification, Healing Stream Totem's reach) is scenario 1738.

#include "support/TestHarness.h"
#include "combat/SpellBonus.h"

TEST(ShamanHealKit_ACriticalHealIsTwiceTheNonCriticalOneWithNoCriticalHealingAura)
{
    CHECK_EQ(Combat::SpellCriticalHealingBonus(1000, 1.0f), uint32(2000));
    CHECK_EQ(Combat::SpellCriticalHealingBonus(3333, 1.0f), uint32(6666));
    CHECK_EQ(Combat::SpellCriticalHealingBonus(1, 1.0f), uint32(2));
    // a heal of nothing stays nothing
    CHECK_EQ(Combat::SpellCriticalHealingBonus(0, 1.0f), uint32(0));
}

TEST(ShamanHealKit_ACriticalHealingAuraMultipliesTheDoubledHeal)
{
    // The doubling comes first and the aura's product after it, truncated: 1000 doubles to 2000, and at 1.5 gives 3000.
    CHECK_EQ(Combat::SpellCriticalHealingBonus(1000, 1.5f), uint32(3000));
    CHECK_EQ(Combat::SpellCriticalHealingBonus(1001, 1.0f), uint32(2002));
}
