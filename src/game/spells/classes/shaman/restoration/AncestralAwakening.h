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

#ifndef MANGOSSERVER_SPELLS_CLASSES_SHAMAN_RESTORATION_ANCESTRALAWAKENING_H
#define MANGOSSERVER_SPELLS_CLASSES_SHAMAN_RESTORATION_ANCESTRALAWAKENING_H

#include "spells/classes/shaman/Shaman.h"

#include <list>
#include <vector>

/**
 * @file AncestralAwakening.h
 * @brief Ancestral Awakening (51556, 51557, 51558): the proc that heals the lowest-percent friend within 40 yards for a
 * share of a critical heal: the leaves of AncestralAwakening.cpp.
 *
 * Effect 0 of each rank holds the percent (10, 20, 30) and procs on a critical Healing Wave, Healing Surge, Riptide,
 * Greater Healing Wave or Unleash Life (the proc row's masks). The proc casts 52759 at the shaman with the percent of
 * the whole heal, overheal included; 52759 picks the friend (the raid or party and their pets by health, the first
 * within 40 yards of the shaman) and casts 52752, the heal, at it; 52752 takes Deep Healing for that friend's health,
 * which the engine's mastery loop cannot give it (the spell has no family).
 */

namespace Shaman
{
    /// Registers Ancestral Awakening's rows on `registry`: an on-proc row on each rank (51556, 51557, 51558), a
    /// target-selection and a dummy-effect row on 52759 and a done row on 52752; answers 6, the rows registered.
    uint32 RegisterAncestralAwakening(SpellHandlerRegistry& registry);

    /// The base point 52759 carries: `percent` of `heal`, rounded down; 0 for a percent or a heal of 0 or less.
    int32 AncestralAwakeningAmount(int32 percent, uint32 heal);

    /// The index in `distances` (each a unit's distance from the shaman, in the list's order) of the first within `range`
    /// yards; -1 when none is. The list is by health, so the first within range is the lowest percent within it.
    int AwakeningPickIndex(std::vector<float> const& distances, float range);

    /// Leaves in `targets` only the first unit within `range` yards of `caster`; the list is empty when none is.
    void AwakeningPick(std::list<Unit*>& targets, Unit const& caster, float range);
}

#endif
