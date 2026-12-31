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

#ifndef MANGOS_H_ARCHAEOLOGYRULES
#define MANGOS_H_ARCHAEOLOGYRULES

#include "Platform/Define.h"
#include "data/dbc/SharedDefines.h"
#include "data/world/ArchaeologyStore.h"
#include "spells/pipeline/ResearchPayment.h"

#include <functional>
#include <set>
#include <vector>

/**
 * Archaeology's rules, each a function of what it is given: the outlines, the survey's answer, the
 * choice of dig sites and artifacts and what a solve takes. Chance comes from the roll passed in.
 */
namespace ArchaeologyRules
{
    constexpr uint32 SITES_PER_CONTINENT = 4;
    constexpr uint32 FINDS_PER_SITE = 3;
    constexpr uint32 KEYSTONE_FRAGMENTS = 12;

    /// The continents a player is given dig sites on.
    constexpr uint32 CONTINENTS[] = { 0, 1, 530, 571 };

    /// A whole number from `min` to `max`, both included.
    typedef std::function<uint32(uint32 min, uint32 max)> Roll;

    /// Whether the point lies inside the outline, seen from above.
    bool InOutline(std::vector<ArchaeologyPoint> const& outline, float x, float y);

    /// What a survey answers at a distance from the find.
    enum class Survey : uint8
    {
        Find,           ///< the find itself shows
        Green,
        Yellow,
        Red
    };

    Survey SurveyAt(float distance, float find, float green, float yellow);

    /// The way the survey tool faces: the bearing of the find, off by no more than `cone` radians.
    float ToolFacing(float bearing, float cone, Roll const& roll);

    /// The fragments of a find with a bonus of `percent`, to the nearest one.
    uint32 FragmentsWithBonus(uint32 count, int32 percent);

    /// The fragments a project costs once `keystones` are set into it.
    uint32 FragmentsNeeded(ArchaeologyProject const& project, uint32 keystones);

    /// The race's next artifact: with `rareChance` percent one of the rares `skill` opens and the
    /// character has not solved, otherwise a common one. 0 when the race has none to give.
    uint32 PickProject(ArchaeologyCatalog const& catalog, uint32 branch, uint32 skill,
                       std::set<uint32> const& solved, uint32 rareChance, Roll const& roll);

    /// Whether every rare of the race has been solved.
    bool AllRaresSolved(ArchaeologyCatalog const& catalog, uint32 branch, std::set<uint32> const& solved);

    /// What a new dig site is chosen for.
    struct SiteChoice
    {
        uint32 mapId = 0;
        uint32 skill = 0;
        uint32 level = 0;
        std::set<uint32> excluded;          ///< sites held, and the one just emptied
        uint32 doneRaceWeight = 50;         ///< percent weight of a race with every rare solved
    };

    /// How many different artifacts of `solved` are of the rarity (0 common, 1 rare; -1 either) and of the
    /// race (0 any).
    uint32 CountSolved(ArchaeologyCatalog const& catalog, std::set<uint32> const& solved, int32 rarity, uint32 branch);

    /// A site of the map the character meets and does not hold; 0 when there is none.
    uint32 PickSite(ArchaeologyCatalog const& catalog, SiteChoice const& choice,
                    std::set<uint32> const& solved, Roll const& roll);

    /// What a solve cast offers and what its caster has.
    struct Solve
    {
        ArchaeologyBranch const* branch = nullptr;
        ArchaeologyProject const* project = nullptr;
        uint32 currentProject = 0;          ///< the race's project now
        uint32 skill = 0;
        ResearchPayment payment;
        uint32 fragmentsHeld = 0;
        uint32 keystonesHeld = 0;           ///< in the bags
    };

    /// SPELL_CAST_OK when the solve may be made, otherwise the client's reason.
    SpellCastResult CheckSolve(Solve const& solve);
}

#endif
