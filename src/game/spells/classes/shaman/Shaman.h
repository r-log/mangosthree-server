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

#ifndef MANGOSSERVER_SPELLS_CLASSES_SHAMAN_SHAMAN_H
#define MANGOSSERVER_SPELLS_CLASSES_SHAMAN_SHAMAN_H

#include "spells/classes/ClassScripts.h"
#include "spells/SpellScriptHooks.h"

#include <cstddef>
#include <vector>

/**
 * @file Shaman.h
 * @brief The shaman's spell scripts, registered by spell id in the spell handler registry.
 *
 * Shaman.cpp holds RegisterShamanScripts and the list of the folder's mechanic files. Every other .cpp under this
 * folder, in a spec folder below it (elemental/, enhancement/, restoration/: the talent tree a talent sits in, the
 * skill line a baseline spell is taught by), in totems/ (what a totem casts or carries) or in pets/ (what an elemental
 * or a wolf casts or carries), is a mechanic file: <Mechanic>.cpp, its name unique within the class, defines
 * Shaman::Register<Mechanic>, which registers the file's rows (a Row table per legacy site of SpellHandlerRegistry.h
 * through RegisterRows, and RegisterScript or RegisterRanks per script hook of SpellScriptHooks.h) and answers the rows
 * and defaults it registered. src/game/CMakeLists.txt lists the folder's mechanic files at configure time, in file-name
 * order (from ClassScriptFiles.inc.in, see ClassScripts.h), and RegisterShamanScripts calls each of them, so a new
 * mechanic file needs no line in any other file. A mechanic file declares its leaves in a header of its own,
 * <Mechanic>.h, and includes this one for the helpers below.
 */

/// Registers every shaman row: those of each mechanic file under the folder, in file-name order (Shaman::ScriptFiles).
/// Returns the rows and defaults registered; a row whose key was taken does not change the table, so a caller that
/// finds fewer keys than rows has a duplicate.
uint32 RegisterShamanScripts(SpellHandlerRegistry& registry);

namespace Shaman
{
    using ClassScripts::Row;
    using ClassScripts::RegisterRows;
    using ClassScripts::ScriptFile;
    using ClassScripts::RegisterFiles;

    /// Every mechanic file under the folder, by file name: each .cpp under spells/classes/shaman but Shaman.cpp, as
    /// src/game/CMakeLists.txt found them at configure time.
    std::vector<ScriptFile> const& ScriptFiles();

    /// The factor Deep Healing (the Restoration mastery, 77226) puts on a heal of `caster` on `target`:
    /// 1 + `coefficient` x `points` x (1 - `health` / `maxHealth`) / 100, where `coefficient` is the mastery's bonus
    /// coefficient (3.0), `points` the caster's mastery points and `health` and `maxHealth` the target's. 1 for a
    /// target of no maximum health, for a coefficient or points of 0 or less, and a target above its maximum health
    /// counts as full.
    float DeepHealingMultiplier(float coefficient, float points, uint32 health, uint32 maxHealth);

    /// The same factor read from `caster` and `target`: the coefficient from 77226's effect 0, the points from the
    /// caster's PLAYER_MASTERY, the health the target's now. 1 for a caster that is no player or holds no 77226. Used
    /// where a heal's amount is fixed outside Unit::SpellHealingBonusDone's own Deep Healing loop (Earth Shield's, at
    /// the cast).
    float DeepHealingMultiplier(Unit const& caster, Unit const& target);
}

#endif
