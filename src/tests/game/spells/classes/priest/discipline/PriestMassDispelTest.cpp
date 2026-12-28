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

/// Tests of spells/classes/priest/discipline/MassDispel.cpp: the rows the file registers, in the game's table too;
/// and which of two units is taken first. Scenario 3670 records the cast in play.

#include "support/TestHarness.h"
#include "spells/classes/priest/discipline/MassDispel.h"
#include "spells/hooks/AfterCastHook.h"
#include "spells/hooks/SelectTargetsHook.h"
#include "spells/handlers/SpellHandlerRegistry.h"

#include <cstddef>

namespace
{
    uint32 const MASS_DISPEL = 32375;
    uint32 const MASS_DISPEL_ENEMIES = 32592;
}

TEST(PriestMassDispel_TheFileHoldsItsThreeRowsInTheGame)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Priest::RegisterMassDispel(registry), uint32(3));
    CHECK_EQ(registry.Count(), std::size_t(3));
    CHECK_EQ(registry.CountAt(SelectTargetsHook::Key), std::size_t(2));
    CHECK_EQ(registry.CountAt(AfterCastHook::Key), std::size_t(1));
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    for (uint32 spellId : { MASS_DISPEL, MASS_DISPEL_ENEMIES })
    {
        CHECK(registry.Find<SelectTargetsHook>(spellId) != NULL);
        CHECK(game.Find<SelectTargetsHook>(spellId) == registry.Find<SelectTargetsHook>(spellId));
    }
    CHECK(game.Find<AfterCastHook>(MASS_DISPEL) == registry.Find<AfterCastHook>(MASS_DISPEL));
    CHECK(registry.Find<AfterCastHook>(MASS_DISPEL_ENEMIES) == NULL);
}

TEST(PriestMassDispel_ADispellableUnitIsTakenFirstThenTheNearer)
{
    CHECK(Priest::MassDispelTakenBefore(true, 14.0f, false, 1.0f));
    CHECK(!Priest::MassDispelTakenBefore(false, 1.0f, true, 14.0f));
    CHECK(Priest::MassDispelTakenBefore(true, 2.0f, true, 3.0f));
    CHECK(Priest::MassDispelTakenBefore(false, 2.0f, false, 3.0f));
    CHECK(!Priest::MassDispelTakenBefore(true, 3.0f, true, 3.0f));
}
