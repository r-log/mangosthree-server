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

/// Tests of hunter/beast_mastery/BestialWrath.cpp: its mechanics and its rows. The casts need a map: the scenarios
/// hunter-bestial-wrath and hunter-beast-within judge them.

#include "support/TestHarness.h"
#include "support/SpellHandlerGolden.h"
#include "data/dbc/SharedDefines.h"
#include "spells/classes/hunter/beast_mastery/BestialWrath.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/hooks/AuraApplyHook.h"
#include "spells/hooks/AuraRemoveHook.h"

#include <algorithm>
#include <cstddef>
#include <utility>
#include <vector>

TEST(HunterBestialWrath_TheMechanicsAreTheEnginesListOfControlAndSnares)
{
    std::vector<uint32> const mechanics = Hunter::BestialWrathMechanics();
    CHECK_EQ(mechanics.size(), std::size_t(17));
    uint32 mask = 0;
    for (uint32 mechanic : mechanics)
    {
        mask |= 1u << (mechanic - 1);
    }
    CHECK_EQ(mask, uint32(IMMUNE_TO_MOVEMENT_IMPAIRMENT_AND_LOSS_CONTROL_MASK));
    for (uint32 held : { 1u, 5u, 7u, 11u, 12u, 17u, 24u })
    {
        CHECK(std::find(mechanics.begin(), mechanics.end(), held) != mechanics.end());
    }
    for (uint32 left : { uint32(MECHANIC_DISARM), uint32(MECHANIC_SILENCE) })
    {
        CHECK(std::find(mechanics.begin(), mechanics.end(), left) == mechanics.end());
    }
}

TEST(HunterBestialWrath_TheFileHoldsTheAurasRows)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Hunter::RegisterBestialWrath(registry), uint32(2));
    CHECK_EQ(registry.Count(), std::size_t(2));
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(game.Find<AuraApplyHook>(19574) == registry.Find<AuraApplyHook>(19574));
    CHECK(game.Find<AuraRemoveHook>(19574) == registry.Find<AuraRemoveHook>(19574));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AuraApplyHook::Key), 19574u)));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AuraRemoveHook::Key), 19574u)));
}
