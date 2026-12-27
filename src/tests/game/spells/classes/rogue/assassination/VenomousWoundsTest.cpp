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
 * @file VenomousWoundsTest.cpp
 * @brief Venomous Wounds (spells/classes/rogue/assassination/VenomousWounds.cpp): its rows and the Rupture refund.
 */

#include "support/TestHarness.h"
#include "spells/classes/rogue/assassination/VenomousWounds.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/hooks/AuraRemoveHook.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/OnProcHook.h"
#include "support/SpellHandlerGolden.h"

#include <utility>

TEST(RogueVenomousWounds_TheFileHoldsItsRowsInTheGameAndTheGolden)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Rogue::RegisterVenomousWounds(registry), uint32(5));
    CHECK_EQ(registry.Count(), std::size_t(5));

    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    for (uint32 spell : { 79133u, 79134u })
    {
        CHECK(registry.Find<CheckProcHook>(spell) != NULL);
        CHECK(game.Find<CheckProcHook>(spell) == registry.Find<CheckProcHook>(spell));
        CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(CheckProcHook::Key), spell)));
        CHECK(registry.Find<OnProcHook>(spell) != NULL);
        CHECK(game.Find<OnProcHook>(spell) == registry.Find<OnProcHook>(spell));
        CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(OnProcHook::Key), spell)));
    }
    CHECK(registry.Find<AuraRemoveHook>(1943) != NULL);
    CHECK(game.Find<AuraRemoveHook>(1943) == registry.Find<AuraRemoveHook>(1943));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AuraRemoveHook::Key), uint32(1943))));
}

TEST(RogueVenomousWounds_ADeathPaysForEachFullTwoSecondsLeft)
{
    CHECK_EQ(Rogue::RuptureRefund(11000, 10), 50);
    CHECK_EQ(Rogue::RuptureRefund(2000, 10), 10);
    CHECK_EQ(Rogue::RuptureRefund(1999, 10), 0);
    CHECK_EQ(Rogue::RuptureRefund(0, 10), 0);
    CHECK_EQ(Rogue::RuptureRefund(-1, 10), 0);
    CHECK_EQ(Rogue::RuptureRefund(11000, 0), 0);
}
