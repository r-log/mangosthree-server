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
#include "spells/classes/hunter/marksmanship/ChimeraShot.h"
#include "spells/data/tables/HealTables.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/hooks/DummyEffectHook.h"
#include "support/SpellHandlerGolden.h"

#include <utility>

/**
 * @file HunterChimeraShotTest.cpp
 * @brief Chimera Shot (spells/classes/hunter/marksmanship/ChimeraShot.cpp): its row, and the critical of its heal.
 */

TEST(HunterChimeraShot_TheShotHasItsRow)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Hunter::RegisterChimeraShot(registry), uint32(1));
    CHECK_EQ(registry.Count(), std::size_t(1));

    CHECK(SpellHandlerRegistry::Game().Find<DummyEffectHook>(53209) != NULL);
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(DummyEffectHook::Key), uint32(53209))));
}

TEST(HunterChimeraShot_ItsHealIsThePercentHealThatCrits)
{
    CHECK(Spells::PercentHealCrits(53353));
    CHECK(!Spells::PercentHealCrits(53352));
    CHECK(!Spells::PercentHealCrits(53354));
    CHECK(!Spells::PercentHealCrits(34428));
}
