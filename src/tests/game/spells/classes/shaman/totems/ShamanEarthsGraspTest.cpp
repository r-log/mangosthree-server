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

/// Tests of the Earth's Grasp row of spells/classes/shaman/totems/EarthbindTotem.cpp: the root's check-cast row, in the
/// game's table too, the rule that rank 2 always roots, rank 1 on its chance's roll and no rank never, and the check run
/// on a bare creature (update fields allocated; no world, map, template or AI), which has no owner and so no talent.
/// Scenario 1693 records the root on the Camels around the totem for rank 2 and counts it over ten drops for rank 1.

#include "support/TestHarness.h"
#include "spells/classes/shaman/totems/EarthbindTotem.h"
#include "spells/data/SpellMgr.h"
#include "spells/hooks/CheckCastHook.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "game/spells/classes/shaman/ShamanTestHelpers.h"

#include <cstddef>

using namespace ShamanTests;

namespace
{
    uint32 const EARTHS_GRASP_ROOT = 64695;
}

TEST(ShamanEarthsGrasp_TheRootHoldsACheckCastRowInTheGame)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Shaman::RegisterEarthbindTotem(registry), uint32(3));
    CHECK_EQ(registry.CountAt(CheckCastHook::Key), std::size_t(1));
    CHECK(registry.Find<CheckCastHook>(EARTHS_GRASP_ROOT) != NULL);
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(game.Find<CheckCastHook>(EARTHS_GRASP_ROOT) == registry.Find<CheckCastHook>(EARTHS_GRASP_ROOT));
    // The ranks (51483, 51485) and Earthbind's pulse (3600) hold no check-cast row.
    for (uint32 spellId : { 51483u, 51485u, 3600u })
    {
        CHECK(registry.Find<CheckCastHook>(spellId) == NULL);
    }
}

TEST(ShamanEarthsGrasp_RankTwoAlwaysRootsAndRankOneRollsItsChance)
{
    // Rank 2 roots whatever the roll, even with rank 1 held as well.
    for (int32 roll : { 0, 49, 50, 99 })
    {
        CHECK(Shaman::EarthsGraspRoots(false, true, roll, 50));
        CHECK(Shaman::EarthsGraspRoots(true, true, roll, 50));
    }
    // Rank 1 roots below its chance (50) and not at or above it.
    CHECK(Shaman::EarthsGraspRoots(true, false, 0, 50));
    CHECK(Shaman::EarthsGraspRoots(true, false, 49, 50));
    CHECK(!Shaman::EarthsGraspRoots(true, false, 50, 50));
    CHECK(!Shaman::EarthsGraspRoots(true, false, 99, 50));
    // A chance of 0 (the rank missing from the data) never roots.
    CHECK(!Shaman::EarthsGraspRoots(true, false, 0, 0));
}

TEST(ShamanEarthsGrasp_NoRankNeverRoots)
{
    for (int32 roll : { 0, 49, 50, 99 })
    {
        CHECK(!Shaman::EarthsGraspRoots(false, false, roll, 50));
        CHECK(!Shaman::EarthsGraspRoots(false, false, roll, 100));
    }
}

TEST(ShamanEarthsGrasp_ATotemWithNoOwnerIsRefusedWithoutAReport)
{
    SpellRowStorage storage;
    SpellEntry const& root = SpellRow(storage, EARTHS_GRASP_ROOT);
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    BareCreature totem;
    totem.Be(EARTHBIND_TOTEM_ENTRY, 62);
    CheckCastContext check(totem, &totem, root, true);
    SpellHandlerOutcome<SpellCastResult> const refused = game.Dispatch<CheckCastHook>(EARTHS_GRASP_ROOT, check);
    CHECK(refused.IsReturn());
    CHECK_EQ(int32(refused.GetValue()), int32(SPELL_FAILED_DONT_REPORT));
}
