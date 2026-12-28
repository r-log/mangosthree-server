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

#ifndef MANGOSSERVER_SPELLS_CLASSES_WARLOCK_WARLOCK_H
#define MANGOSSERVER_SPELLS_CLASSES_WARLOCK_WARLOCK_H

#include "spells/classes/ClassScripts.h"
#include "spells/hooks/AuraHandle.h"

#include <cstddef>
#include <vector>

struct AuraRemoveContext;
struct SpellEntry;
class Unit;

/**
 * @file Warlock.h
 * @brief The warlock's spell scripts, registered by spell id in the spell handler registry.
 *
 * Warlock.cpp holds RegisterWarlockScripts and the list of the folder's mechanic files. Every other .cpp under this
 * folder, in a spec folder below it (affliction/, demonology/, destruction/: the talent tree a talent sits in, the
 * skill line a baseline spell is taught by) or in pets/ (what a demon casts or carries), is a mechanic file:
 * <Mechanic>.cpp, its name unique within the class, defines Warlock::Register<Mechanic>, which registers the file's
 * rows (a Row table per legacy site of SpellHandlerRegistry.h through RegisterRows, and RegisterScript or
 * RegisterRanks per script hook of spells/hooks/) and answers the rows and defaults it registered.
 * src/game/CMakeLists.txt lists the folder's mechanic files at configure time, in file-name order (from
 * ClassScriptFiles.inc.in, see ClassScripts.h), and RegisterWarlockScripts calls each of them, so a new mechanic file
 * needs no line in any other file. A mechanic file declares its leaves in a header of its own, <Mechanic>.h, and
 * includes this one for the helpers below.
 */

/// Registers every warlock row: those of each mechanic file under the folder, in file-name order
/// (Warlock::ScriptFiles).
/// Returns the rows and defaults registered; a row whose key was taken does not change the table, so a caller that
/// finds fewer keys than rows has a duplicate.
uint32 RegisterWarlockScripts(SpellHandlerRegistry& registry);

namespace Warlock
{
    using ClassScripts::Row;
    using ClassScripts::RegisterRows;
    using ClassScripts::ScriptFile;
    using ClassScripts::RegisterFiles;

    /// Every mechanic file under the folder, by file name: each .cpp under spells/classes/warlock but Warlock.cpp, as
    /// src/game/CMakeLists.txt found them at configure time.
    std::vector<ScriptFile> const& ScriptFiles();

    /// Whether the removal of an aura a script watches for a kill pays the warlock that cast it: the aura left its
    /// target with its death (`mode` is AURA_REMOVE_BY_DEATH; an expiry, a cancel, a dispel or any other removal pays
    /// nothing), the unit that cast it is a player (`killerIsPlayer`: a creature has no reward to take) and the kill
    /// yields experience or honor (`killYieldsReward`, MaNGOS::XP::YieldsExperienceOrHonor). The client's text of Drain
    /// Soul and Shadowburn: "dies ... and yields experience or honor".
    bool KillPays(AuraRemoveMode mode, bool killerIsPlayer, bool killYieldsReward);

    /// Whether the removal `ctx` describes pays the warlock that cast the removed aura (KillPays): the removal is the
    /// target's death and the caster, found and a player, gets experience or honor for the kill (the levels and
    /// Unit::GrantsXPAtKill of the units). The target is read only once the removal is a death and the caster a
    /// player, so any other removal asks nothing of it.
    bool KillPaysAtRemoval(AuraRemoveContext const& ctx);

    /// Whether the cast of `spell` that `caster` is finishing took a cast time: the spell in his generic slot is that
    /// spell and was given one when it began. An instant cast of it answers false, whether the slot holds it or not.
    bool CastHadTime(Unit const& caster, SpellEntry const& spell);
}

#endif
