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

#include "combat/WeaponPoison.h"
#include "spells/classes/rogue/assassination/DeadlyPoison.h"
#include "spells/data/tables/AuraRuleTables.h"
#include "spells/data/tables/TargetingTables.h"
#include "data/dbc/SharedDefines.h"

#include <cmath>

TEST(WeaponPoison_AnAvoidedSwingStartsNoEnchantment)
{
    CHECK(!Combat::SwingStartsEnchants(MELEE_HIT_EVADE));
    CHECK(!Combat::SwingStartsEnchants(MELEE_HIT_MISS));
    CHECK(!Combat::SwingStartsEnchants(MELEE_HIT_DODGE));
    CHECK(!Combat::SwingStartsEnchants(MELEE_HIT_PARRY));
    CHECK(Combat::SwingStartsEnchants(MELEE_HIT_BLOCK));
    CHECK(Combat::SwingStartsEnchants(MELEE_HIT_GLANCING));
    CHECK(Combat::SwingStartsEnchants(MELEE_HIT_CRIT));
    CHECK(Combat::SwingStartsEnchants(MELEE_HIT_CRUSHING));
    CHECK(Combat::SwingStartsEnchants(MELEE_HIT_NORMAL));
}

TEST(WeaponPoison_ThePoisonRatesGoByTheWeaponsSpeed)
{
    // Instant 8.5714 and Wound 21.4286 a minute on a 1.8 s dagger
    CHECK(std::fabs(Combat::EnchantChance(8.5714f, 1800, 0, 0.0f) - 25.71f) < 0.01f);
    CHECK(std::fabs(Combat::EnchantChance(21.4286f, 1800, 0, 0.0f) - 64.29f) < 0.01f);
}

TEST(WeaponPoison_WithoutARateTheEnchantmentsOwnChanceCounts)
{
    CHECK(Combat::EnchantChance(0.0f, 1800, 50, 3.0f) == 50.0f);
    CHECK(Combat::EnchantChance(0.0f, 1800, 0, 3.0f) == 3.0f);
}

TEST(WeaponPoison_DeadlyStartsTheOtherWeaponsPoison)
{
    CHECK_EQ(int(Rogue::OtherWeapon(BASE_ATTACK)), int(OFF_ATTACK));
    CHECK_EQ(int(Rogue::OtherWeapon(OFF_ATTACK)), int(BASE_ATTACK));
    CHECK_EQ(int(Rogue::OtherWeapon(RANGED_ATTACK)), int(BASE_ATTACK));
}

TEST(WeaponPoison_OnlyShivsStrikeFollowsItsTrigger)
{
    CHECK(Spells::FollowsItsTrigger(5940));
    CHECK(!Spells::FollowsItsTrigger(5938));
    CHECK(!Spells::FollowsItsTrigger(8680));
}

TEST(WeaponPoison_DeadlyGivesItsAuraStateByTable)
{
    CHECK_EQ(int(Spells::HolderAuraState(2818)), int(AURA_STATE_DEADLY_POISON));
}
