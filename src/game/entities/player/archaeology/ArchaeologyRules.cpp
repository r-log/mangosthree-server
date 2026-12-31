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

/// @file ArchaeologyRules.cpp
/// @brief Archaeology's rules, without state.

#include "ArchaeologyRules.h"
#include "Utilities/MathDefines.h"

#include <algorithm>
#include <cmath>
#include <set>
#include <utility>
#include <vector>

namespace ArchaeologyRules
{
    bool InOutline(std::vector<ArchaeologyPoint> const& outline, float x, float y)
    {
        bool inside = false;
        for (size_t i = 0, j = outline.size() - 1; i < outline.size(); j = i++)
        {
            ArchaeologyPoint const& a = outline[i];
            ArchaeologyPoint const& b = outline[j];
            if ((a.y > y) != (b.y > y) && x < (b.x - a.x) * (y - a.y) / (b.y - a.y) + a.x)
            {
                inside = !inside;
            }
        }
        return inside;
    }

    Survey SurveyAt(float distance, float find, float green, float yellow)
    {
        if (distance <= find)
        {
            return Survey::Find;
        }
        if (distance <= green)
        {
            return Survey::Green;
        }
        return distance <= yellow ? Survey::Yellow : Survey::Red;
    }

    float ToolFacing(float bearing, float cone, Roll const& roll)
    {
        float const share = float(roll(0, 1000)) / 500.0f - 1.0f;
        float facing = std::fmod(bearing + share * cone, float(2 * M_PI));
        return facing < 0.0f ? facing + float(2 * M_PI) : facing;
    }

    uint32 FragmentsWithBonus(uint32 count, int32 percent)
    {
        return uint32((uint64(count) * uint32(std::max(100 + percent, 0)) + 50) / 100);
    }

    uint32 FragmentsNeeded(ArchaeologyProject const& project, uint32 keystones)
    {
        uint64 const value = uint64(keystones) * KEYSTONE_FRAGMENTS;
        return value >= project.fragments ? 0 : project.fragments - uint32(value);
    }

    uint32 PickProject(ArchaeologyCatalog const& catalog, uint32 branch, uint32 skill,
                       std::set<uint32> const& solved, uint32 rareChance, Roll const& roll)
    {
        std::vector<uint32> commons;
        std::vector<uint32> rares;
        for (auto const& [id, project] : catalog.projects)
        {
            if (project.branch != branch)
            {
                continue;
            }
            if (!project.rare)
            {
                commons.push_back(id);
            }
            else if (project.minSkill <= skill && !solved.count(id))
            {
                rares.push_back(id);
            }
        }

        bool const rare = !rares.empty() && (commons.empty() || roll(1, 100) <= rareChance);
        std::vector<uint32> const& from = rare ? rares : commons;
        return from.empty() ? 0 : from[roll(0, uint32(from.size()) - 1)];
    }

    bool AllRaresSolved(ArchaeologyCatalog const& catalog, uint32 branch, std::set<uint32> const& solved)
    {
        bool any = false;
        for (auto const& [id, project] : catalog.projects)
        {
            if (project.branch == branch && project.rare)
            {
                if (!solved.count(id))
                {
                    return false;
                }
                any = true;
            }
        }
        return any;
    }

    uint32 CountSolved(ArchaeologyCatalog const& catalog, std::set<uint32> const& solved, int32 rarity, uint32 branch)
    {
        uint32 count = 0;
        for (uint32 id : solved)
        {
            ArchaeologyProject const* project = catalog.Project(id);
            if (project && (rarity < 0 || int32(project->rare) == rarity) && (!branch || project->branch == branch))
            {
                ++count;
            }
        }
        return count;
    }

    uint32 PickSite(ArchaeologyCatalog const& catalog, SiteChoice const& choice,
                    std::set<uint32> const& solved, Roll const& roll)
    {
        std::vector<std::pair<uint32, uint32>> candidates;          // site, weight
        uint32 total = 0;
        for (auto const& [id, site] : catalog.sites)
        {
            if (site.mapId != choice.mapId || site.skill > choice.skill || site.level > choice.level ||
                choice.excluded.count(id))
            {
                continue;
            }
            uint32 const weight = AllRaresSolved(catalog, site.branch, solved) ? choice.doneRaceWeight : 100;
            candidates.emplace_back(id, weight);
            total += weight;
        }

        if (candidates.empty())
        {
            return 0;
        }
        if (!total)                             // only finished races are left: each as likely
        {
            return candidates[roll(0, uint32(candidates.size()) - 1)].first;
        }

        uint32 point = roll(1, total);
        for (auto const& [id, weight] : candidates)
        {
            if (point <= weight)
            {
                return id;
            }
            point -= weight;
        }
        return candidates.back().first;
    }

    SpellCastResult CheckSolve(Solve const& solve)
    {
        ArchaeologyProject const& project = *solve.project;
        ResearchPayment const& paid = solve.payment;

        // the client reads "not enough" as too few fragments or another project by now
        if (project.id != solve.currentProject)
        {
            return SPELL_FAILED_CURRENCY_WEIGHT_NOT_ENOUGH;
        }
        if (project.rare && solve.skill < project.minSkill)
        {
            return SPELL_FAILED_MIN_SKILL;
        }
        if (paid.malformed ||
            (paid.currencyCount && paid.currencyId != solve.branch->currency) ||
            (paid.keystoneCount && paid.keystoneItem != solve.branch->keystoneItem))
        {
            return SPELL_FAILED_CURRENCY_WEIGHT_MISMATCH;
        }
        if (paid.keystoneCount > project.sockets)
        {
            return SPELL_FAILED_CURRENCY_WEIGHT_TOO_MUCH;
        }

        uint32 const needed = FragmentsNeeded(project, paid.keystoneCount);
        if (paid.currencyCount < needed || solve.fragmentsHeld < needed || solve.keystonesHeld < paid.keystoneCount)
        {
            return SPELL_FAILED_CURRENCY_WEIGHT_NOT_ENOUGH;
        }
        return SPELL_CAST_OK;
    }
}
