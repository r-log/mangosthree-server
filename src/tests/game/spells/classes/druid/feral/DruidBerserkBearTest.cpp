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

/**
 * @file DruidBerserkBearTest.cpp
 * @brief Berserk's Bear Form part (spells/classes/druid/feral/BerserkBear.cpp): its rows and its chance.
 */

#include "support/TestHarness.h"
#include "spells/classes/druid/feral/BerserkBear.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/hooks/AfterCastHook.h"
#include "spells/hooks/AuraApplyHook.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/PeriodicTickHook.h"
#include "support/SpellHandlerGolden.h"

#include <utility>

TEST(DruidBerserkBear_TheFileHoldsItsRowsInTheGameAndTheGolden)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Druid::RegisterBerserkBear(registry), uint32(4));
    CHECK_EQ(registry.Count(), std::size_t(4));

    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(registry.Find<PeriodicTickHook>(33745) != NULL);
    CHECK(game.Find<PeriodicTickHook>(33745) == registry.Find<PeriodicTickHook>(33745));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(PeriodicTickHook::Key), uint32(33745))));
    CHECK(registry.Find<AuraApplyHook>(93622) != NULL);
    CHECK(game.Find<AuraApplyHook>(93622) == registry.Find<AuraApplyHook>(93622));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AuraApplyHook::Key), uint32(93622))));
    CHECK(registry.Find<CheckProcHook>(93622) != NULL);
    CHECK(game.Find<CheckProcHook>(93622) == registry.Find<CheckProcHook>(93622));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(CheckProcHook::Key), uint32(93622))));
    CHECK(registry.Find<AfterCastHook>(50334) != NULL);
    CHECK(game.Find<AfterCastHook>(50334) == registry.Find<AfterCastHook>(50334));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AfterCastHook::Key), uint32(50334))));
}

TEST(DruidBerserkBear_HalfOfTheTicksResetMangle)
{
    CHECK_EQ(Druid::MANGLE_RESET_CHANCE, 50.0f);
}
