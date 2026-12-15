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

#ifndef MANGOSSERVER_SPELLS_CLASSES_SHARED_SHARED_H
#define MANGOSSERVER_SPELLS_CLASSES_SHARED_SHARED_H

#include "spells/classes/ClassScripts.h"
#include "spells/SpellScriptHooks.h"

#include <cstddef>
#include <vector>

/**
 * @file Shared.h
 * @brief The scripts of the mechanics that belong to more than one class, registered by spell id in the spell handler
 * registry.
 *
 * Shared.cpp holds RegisterSharedScripts and the list of the folder's mechanic files. It has the shape of a class
 * folder (spells/classes/warrior/Warrior.h): every other .cpp under this folder is a mechanic file,
 * <Mechanic>.cpp, its name unique within the folder, which defines Shared::Register<Mechanic> and answers the rows and
 * defaults it registered. src/game/CMakeLists.txt lists the folder's mechanic files at configure time, in file-name
 * order (from ClassScriptFiles.inc.in, see ClassScripts.h), and RegisterSharedScripts calls each of them, so a new
 * mechanic file needs no line in any other file.
 * A mechanic belongs here when its spells belong to two or more classes and the client data does not express the
 * rule (Vengeance: the four tanks' passives, one rule keyed by each class's id; the haste lockout: Bloodlust,
 * Heroism, Time Warp and Ancient Hysteria, one lockout rule); a helper of one class stays in that class's folder;
 * a rule for every spell goes to the engine (spells/, combat/), as the lockout's table does.
 */

/// Registers every shared row: those of each mechanic file under the folder, in file-name order (Shared::ScriptFiles).
/// Returns the rows and defaults registered; a row whose key was taken does not change the table, so a caller that
/// finds fewer keys than rows has a duplicate.
uint32 RegisterSharedScripts(SpellHandlerRegistry& registry);

namespace Shared
{
    using ClassScripts::Row;
    using ClassScripts::RegisterRows;
    using ClassScripts::ScriptFile;
    using ClassScripts::RegisterFiles;

    /// Every mechanic file under the folder, by file name: each .cpp under spells/classes/shared but Shared.cpp, as
    /// src/game/CMakeLists.txt found them at configure time.
    std::vector<ScriptFile> const& ScriptFiles();
}

#endif
