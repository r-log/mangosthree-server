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

/// Tests of deathknight/blood/BloodSetBonuses.cpp: its rows in the game's table and the golden, and Vampiric Brood's
/// share.

#include "support/TestHarness.h"
#include "support/SpellHandlerGolden.h"
#include "spells/classes/deathknight/blood/BloodSetBonuses.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/hooks/AfterCastHook.h"
#include "spells/hooks/AuraAmountHook.h"
#include "spells/hooks/AuraApplyHook.h"
#include "spells/hooks/AuraRemoveHook.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/DamageTakenHook.h"
#include "spells/hooks/LaunchHook.h"

#include <cstddef>
#include <utility>

TEST(DeathKnightBloodSetBonuses_TheFileHoldsItsRowsInTheGame)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(DeathKnight::RegisterBloodSetBonuses(registry), uint32(8));
    CHECK_EQ(registry.Count(), std::size_t(8));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    std::pair<uint32, uint32> const keys[] =
    {
        { AfterCastHook::Key, 48707 }, { LaunchHook::Key, 55233 }, { CheckProcHook::Key, 98956 },
        { AuraRemoveHook::Key, 81256 }, { CheckProcHook::Key, 105552 }, { DamageTakenHook::Key, 105552 },
        { AuraAmountHook::Key, 105588 }, { AuraApplyHook::Key, 105588 }
    };
    for (std::pair<uint32, uint32> const& key : keys)
    {
        CHECK(SpellHandlerGolden::Holds(key));
    }
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(game.Find<AfterCastHook>(48707) == registry.Find<AfterCastHook>(48707));
    CHECK(game.Find<CheckProcHook>(98956) == registry.Find<CheckProcHook>(98956));
    CHECK(game.Find<AuraAmountHook>(105588) == registry.Find<AuraAmountHook>(105588));
}

TEST(DeathKnightBloodSetBonuses_VampiricBroodGivesHalfTheFractionDropped)
{
    CHECK_EQ(DeathKnight::VampiricBroodAmount(25, 50), 12);
    CHECK_EQ(DeathKnight::VampiricBroodAmount(15, 50), 7);
    CHECK_EQ(DeathKnight::VampiricBroodAmount(40, 50), 20);
    CHECK_EQ(DeathKnight::VampiricBroodAmount(0, 50), 0);
}
