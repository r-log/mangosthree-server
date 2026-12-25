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

/// Tests of deathknight/frost/MercilessCombat.cpp: the rows it registers, in the game's table and the golden too,
/// and the factor.

#include "support/TestHarness.h"
#include "support/SpellHandlerGolden.h"
#include "spells/classes/deathknight/frost/MercilessCombat.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/hooks/DamageDoneHook.h"

#include <cstddef>
#include <utility>

TEST(DeathKnightMercilessCombat_TheFileHoldsItsRowsInTheGame)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(DeathKnight::RegisterMercilessCombat(registry), uint32(4));
    CHECK_EQ(registry.Count(), std::size_t(4));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    for (uint32 spellId : { 45477u, 49184u, 49143u, 66196u })
    {
        CHECK(registry.Find<DamageDoneHook>(spellId) != NULL);
        CHECK(game.Find<DamageDoneHook>(spellId) == registry.Find<DamageDoneHook>(spellId));
        CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(DamageDoneHook::Key), spellId)));
    }
}

TEST(DeathKnightMercilessCombat_TheFactorCountsOnlyBelowThirtyFivePercent)
{
    CHECK(DeathKnight::MercilessCombatFactor(0, 34.99f) == 1.0f);
    CHECK(DeathKnight::MercilessCombatFactor(6, 34.99f) == 1.06f);
    CHECK(DeathKnight::MercilessCombatFactor(12, 34.99f) == 1.12f);
    CHECK(DeathKnight::MercilessCombatFactor(6, 35.0f) == 1.0f);
    CHECK(DeathKnight::MercilessCombatFactor(12, 35.0f) == 1.0f);
}
