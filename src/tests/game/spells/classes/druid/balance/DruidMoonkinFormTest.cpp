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
#include "spells/classes/druid/balance/MoonkinForm.h"
#include "spells/data/tables/StackingTables.h"
#include "spells/handlers/SpellHandlerRegistry.h"

/**
 * @file DruidMoonkinFormTest.cpp
 * @brief Moonkin Aura (spells/classes/druid/balance/MoonkinForm.cpp) and the raid's one spell haste it belongs to.
 */

TEST(DruidMoonkinForm_HoldsNoRowOfItsOwn)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Druid::RegisterMoonkinForm(registry), uint32(0));
    CHECK_EQ(registry.Count(), std::size_t(0));
}

TEST(DruidMoonkinForm_ItsAuraIsOneOfTheThreeRaidSpellHastes)
{
    CHECK(Spells::IsRaidSpellHaste(Druid::MOONKIN_AURA));
    CHECK(Spells::IsRaidSpellHaste(2895));      // Wrath of Air
    CHECK(Spells::IsRaidSpellHaste(49868));     // Mind Quickening
    CHECK(!Spells::IsRaidSpellHaste(24858));    // the form itself
    CHECK(!Spells::IsRaidSpellHaste(24905));    // the form passive
    CHECK(!Spells::IsRaidSpellHaste(3738));     // the Wrath of Air Totem's summon
    CHECK(!Spells::IsRaidSpellHaste(0));
}
