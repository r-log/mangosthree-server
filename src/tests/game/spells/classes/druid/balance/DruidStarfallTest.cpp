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
#include "spells/classes/druid/balance/Starfall.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/hooks/DummyEffectHook.h"
#include "spells/hooks/SelectTargetsHook.h"
#include "support/SpellHandlerGolden.h"

#include <utility>

/**
 * @file DruidStarfallTest.cpp
 * @brief Starfall (spells/classes/druid/balance/Starfall.cpp): the enemies a star may fall on, the forms that end the
 * spell and the two rows of its wave.
 */

TEST(DruidStarfall_AStarFallsOnlyOnAnEnemyThatFightsAndIsNeitherCritterStealthedNorHeld)
{
    CHECK(Druid::StarfallMayHit({ true, false, false, false }));
    CHECK(!Druid::StarfallMayHit({ false, false, false, false }));
    CHECK(!Druid::StarfallMayHit({ true, true, false, false }));
    CHECK(!Druid::StarfallMayHit({ true, false, true, false }));
    CHECK(!Druid::StarfallMayHit({ true, false, false, true }));
}

TEST(DruidStarfall_AnAnimalFormEndsIt)
{
    for (ShapeshiftForm form : { FORM_CAT, FORM_BEAR, FORM_TRAVEL, FORM_AQUA, FORM_FLIGHT, FORM_FLIGHT_EPIC })
    {
        CHECK(Druid::EndsStarfall(form));
    }
    CHECK(!Druid::EndsStarfall(FORM_MOONKIN));
    CHECK(!Druid::EndsStarfall(FORM_TREE));
    CHECK(!Druid::EndsStarfall(FORM_NONE));
}

TEST(DruidStarfall_TheWaveHoldsItsTargetAndEffectRows)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Druid::RegisterStarfall(registry), uint32(2));
    CHECK_EQ(registry.Count(), std::size_t(2));
    CHECK(registry.Find<SelectTargetsHook>(Druid::STARFALL_WAVE) != NULL);
    CHECK(registry.Find<DummyEffectHook>(Druid::STARFALL_WAVE) != NULL);

    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(game.Find<SelectTargetsHook>(50286) == registry.Find<SelectTargetsHook>(50286));
    CHECK(game.Find<DummyEffectHook>(50286) == registry.Find<DummyEffectHook>(50286));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(SelectTargetsHook::Key), uint32(50286))));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(DummyEffectHook::Key), uint32(50286))));
}
