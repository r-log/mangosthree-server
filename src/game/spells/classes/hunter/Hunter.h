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

#ifndef MANGOSSERVER_SPELLS_CLASSES_HUNTER_HUNTER_H
#define MANGOSSERVER_SPELLS_CLASSES_HUNTER_HUNTER_H

#include "spells/classes/ClassScripts.h"

#include <vector>

/**
 * @file Hunter.h
 * @brief The hunter's script rows: the list of the folder's mechanic files and their registration.
 *
 * Hunter.cpp holds RegisterHunterScripts and the list of the folder's mechanic files. Every other .cpp under
 * spells/classes/hunter defines Hunter::Register<Mechanic> (the file's name), and RegisterHunterScripts calls each of
 * them, so a new mechanic file is registered without a line here.
 */

/// Registers every hunter row: those of each mechanic file under the folder, in file-name order (Hunter::ScriptFiles).
/// Returns the rows and defaults registered; a row whose key was taken does not change the table, so a caller that
/// finds fewer keys than rows has a duplicate.
uint32 RegisterHunterScripts(SpellHandlerRegistry& registry);

namespace Hunter
{
    using ClassScripts::Row;
    using ClassScripts::RegisterRows;
    using ClassScripts::ScriptFile;
    using ClassScripts::RegisterFiles;
    using ClassScripts::HeldRank;
    using ClassScripts::HeldRankAmount;

    /// Every mechanic file under the folder, by file name: each .cpp under spells/classes/hunter but Hunter.cpp, as
    /// src/game/CMakeLists.txt found them at configure time.
    std::vector<ScriptFile> const& ScriptFiles();
}

#endif
