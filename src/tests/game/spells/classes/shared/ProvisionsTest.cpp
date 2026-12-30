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

/// Tests of the provisions that give each character the stat it wants: the role of a class and primary talent tree,
/// and the food each feast gives a role and the flask of Flask of Battle. The casts themselves need a live player; the harness's item scenarios record
/// them.

#include "support/TestHarness.h"
#include "spells/classes/shared/Provisions.h"
#include "data/dbc/SharedDefines.h"

using Shared::ProvisionRole;
using Shared::ProvisionRoleOf;

TEST(Provisions_TheRoleFollowsTheClassAndTheTalentTree)
{
    CHECK(ProvisionRoleOf(CLASS_WARRIOR, 746) == ProvisionRole::Strength);      // Arms
    CHECK(ProvisionRoleOf(CLASS_WARRIOR, 845) == ProvisionRole::PlateTank);     // Protection
    CHECK(ProvisionRoleOf(CLASS_PALADIN, 855) == ProvisionRole::Strength);      // Retribution
    CHECK(ProvisionRoleOf(CLASS_PALADIN, 831) == ProvisionRole::Intellect);     // Holy
    CHECK(ProvisionRoleOf(CLASS_PALADIN, 839) == ProvisionRole::PlateTank);     // Protection
    CHECK(ProvisionRoleOf(CLASS_DEATH_KNIGHT, 398) == ProvisionRole::PlateTank);// Blood
    CHECK(ProvisionRoleOf(CLASS_DEATH_KNIGHT, 399) == ProvisionRole::Strength);
    CHECK(ProvisionRoleOf(CLASS_HUNTER, 0) == ProvisionRole::Agility);
    CHECK(ProvisionRoleOf(CLASS_ROGUE, 181) == ProvisionRole::Agility);
    CHECK(ProvisionRoleOf(CLASS_SHAMAN, 263) == ProvisionRole::Agility);        // Enhancement
    CHECK(ProvisionRoleOf(CLASS_SHAMAN, 261) == ProvisionRole::Intellect);
    CHECK(ProvisionRoleOf(CLASS_DRUID, 750) == ProvisionRole::Agility);         // Feral Combat
    CHECK(ProvisionRoleOf(CLASS_DRUID, 748) == ProvisionRole::Intellect);
    CHECK(ProvisionRoleOf(CLASS_PRIEST, 795) == ProvisionRole::Intellect);
}

TEST(Provisions_EachFeastGivesEachRoleItsFood)
{
    CHECK_EQ(Shared::FeastFood(87763, ProvisionRole::Strength), 87544u);
    CHECK_EQ(Shared::FeastFood(87763, ProvisionRole::Agility), 87566u);
    CHECK_EQ(Shared::FeastFood(87763, ProvisionRole::Intellect), 87567u);
    CHECK_EQ(Shared::FeastFood(87763, ProvisionRole::PlateTank), 87577u);
    CHECK_EQ(Shared::FeastFood(87806, ProvisionRole::Strength), 87584u);
    CHECK_EQ(Shared::FeastFood(87806, ProvisionRole::Agility), 87586u);
    CHECK_EQ(Shared::FeastFood(87806, ProvisionRole::Intellect), 87587u);
    CHECK_EQ(Shared::FeastFood(87806, ProvisionRole::PlateTank), 87601u);
    // the Goblin Barbecue feeds what the Broiled Dragon Feast does
    CHECK_EQ(Shared::FeastFood(87916, ProvisionRole::Strength), 87544u);
    CHECK_EQ(Shared::FeastFood(87916, ProvisionRole::PlateTank), 87577u);
}

TEST(Provisions_EachAntiVenomCuresPoisonsUpToItsLevel)
{
    CHECK_EQ(Shared::AntiVenomLevel(7932), 25u);
    CHECK_EQ(Shared::AntiVenomLevel(7933), 35u);
    CHECK_EQ(Shared::AntiVenomLevel(23786), 60u);
    CHECK_EQ(Shared::AntiVenomLevel(746), 0u);
}

TEST(Provisions_FlaskOfBattleGivesStaminaToATankAndTheRolesStatToTheRest)
{
    CHECK_EQ(Shared::BattleFlask(ProvisionRole::PlateTank, false), 92729u);
    CHECK_EQ(Shared::BattleFlask(ProvisionRole::Strength, false), 92731u);
    CHECK_EQ(Shared::BattleFlask(ProvisionRole::Agility, false), 92725u);
    CHECK_EQ(Shared::BattleFlask(ProvisionRole::Intellect, false), 92730u);
    CHECK_EQ(Shared::BattleFlask(ProvisionRole::Agility, true), 92729u);        // a druid in bear form
}
