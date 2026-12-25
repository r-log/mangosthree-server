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

/// Tests of deathknight/frost/PillarOfFrost.cpp: the rows it registers, in the game's table and the golden too; the
/// mechanic masks of Pillar of Frost and its glyph; and the death knight pairs that share an icon and stand together.
/// The bodies need a map and client spells; the death knight's scenarios judge them.

#include "support/TestHarness.h"
#include "support/SpellHandlerGolden.h"
#include "data/dbc/SharedDefines.h"
#include "spells/classes/deathknight/frost/PillarOfFrost.h"
#include "spells/data/tables/AuraRuleTables.h"
#include "spells/data/tables/StackingTables.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/hooks/AuraApplyHook.h"
#include "spells/hooks/AuraRemoveHook.h"

#include <cstddef>
#include <utility>

TEST(DeathKnightPillarOfFrost_TheFileHoldsItsRowsInTheGame)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(DeathKnight::RegisterPillarOfFrost(registry), uint32(3));
    CHECK_EQ(registry.Count(), std::size_t(3));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(registry.Find<AuraApplyHook>(51271) != NULL);
    CHECK(game.Find<AuraApplyHook>(51271) == registry.Find<AuraApplyHook>(51271));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AuraApplyHook::Key), uint32(51271))));
    CHECK(registry.Find<AuraRemoveHook>(51271) != NULL);
    CHECK(game.Find<AuraRemoveHook>(51271) == registry.Find<AuraRemoveHook>(51271));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AuraRemoveHook::Key), uint32(51271))));
    CHECK(registry.Find<AuraApplyHook>(58635) != NULL);
    CHECK(game.Find<AuraApplyHook>(58635) == registry.Find<AuraApplyHook>(58635));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AuraApplyHook::Key), uint32(58635))));
}

TEST(DeathKnightPillarOfFrost_PillarRefusesTheGripAndItsGlyphTheLossOfControl)
{
    // the data's numbers (1887 and 1615) are not masks of mechanics, so they are not used
    CHECK_EQ(Spells::ImmunityMaskOf(51271, 1887), uint32(1u << (MECHANIC_GRIP - 1)));
    CHECK_EQ(Spells::ImmunityMaskOf(90259, 1615), uint32(0x20CB3A13));
    for (uint32 mechanic : { MECHANIC_SILENCE, MECHANIC_DISARM, MECHANIC_SNARE, MECHANIC_ROOT, MECHANIC_GRIP })
    {
        CHECK_EQ(Spells::ImmunityMaskOf(90259, 1615) & (1u << (mechanic - 1)), uint32(0));
    }

    // Bladestorm keeps its rule, and a spell outside the table its own mask
    CHECK_EQ(Spells::ImmunityMaskOf(46924, 1733), uint32(1729));
    CHECK_EQ(Spells::ImmunityMaskOf(49039, 1887), uint32(1887));
}

TEST(DeathKnightPillarOfFrost_TheDeathKnightPairsStandTogether)
{
    uint32 const pairs[][2] =
    {
        { 3714, 93061 }, { 49039, 50397 }, { 51271, 90259 }, { 48263, 61261 }, { 48263, 63611 }, { 61261, 63611 },
        { 48265, 63622 }, { 48266, 63621 }, { 77535, 101568 }, { 49028, 81256 }, { 70654, 105588 }
    };
    for (auto const& pair : pairs)
    {
        CHECK(Spells::DeathKnightSpellsStack(pair[0], pair[1]));
        CHECK(Spells::DeathKnightSpellsStack(pair[1], pair[0]));
        CHECK(!Spells::DeathKnightSpellsStack(pair[0], pair[0]));
        CHECK(!Spells::DeathKnightSpellsStack(pair[1], pair[1]));
    }

    // two different presences do not
    CHECK(!Spells::DeathKnightSpellsStack(48263, 48265));
    CHECK(!Spells::DeathKnightSpellsStack(48263, 48266));
    CHECK(!Spells::DeathKnightSpellsStack(48265, 48266));
    CHECK(!Spells::DeathKnightSpellsStack(48266, 63622));
}
