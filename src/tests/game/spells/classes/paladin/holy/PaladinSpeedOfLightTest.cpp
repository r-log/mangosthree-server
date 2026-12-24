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

/// Tests of spells/classes/paladin/holy/SpeedOfLight.cpp: the one after-cast row on Divine Protection (498), in the
/// game's table too, and the base points the leaf gives the buff. That 642, Holy Shock and Holy Radiance carry no row of
/// this file, and what the cast leaves on the paladin, are the registry's and scenario 2144's.

#include "support/TestHarness.h"
#include "spells/classes/paladin/holy/SpeedOfLight.h"
#include "spells/data/SpellMgr.h"
#include "game/spells/classes/paladin/PaladinTestHelpers.h"
#include "spells/hooks/AfterCastHook.h"

#include <cstddef>

using namespace PaladinTests;

TEST(PaladinSpeedOfLight_TheFileHoldsItsOneRowOnDivineProtectionInTheGame)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Paladin::RegisterSpeedOfLight(registry), uint32(1));
    CHECK_EQ(registry.Count(), std::size_t(1));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(AfterCastHook::Key), std::size_t(1));
    CHECK(registry.Find<AfterCastHook>(498) != NULL);
    CHECK(SpellHandlerRegistry::Game().Find<AfterCastHook>(498) == registry.Find<AfterCastHook>(498));

    // Divine Shield, Holy Shock, Holy Radiance and the talent's own spells have no row of this file.
    for (uint32 spellId : { 642u, 20473u, 82327u, 85495u, 85497u, 85498u, 85499u })
    {
        CHECK(registry.Find<AfterCastHook>(spellId) == NULL);
    }
}

TEST(PaladinSpeedOfLight_TheBuffTakesTheRanksPercentAsItsBasePoints)
{
    CHECK_EQ(Paladin::SpeedOfLightPoints(20), 20);
    CHECK_EQ(Paladin::SpeedOfLightPoints(40), 40);
    CHECK_EQ(Paladin::SpeedOfLightPoints(60), 60);
    CHECK_EQ(Paladin::SpeedOfLightPoints(0), 0);
    CHECK_EQ(Paladin::SpeedOfLightPoints(-20), 0);
}
