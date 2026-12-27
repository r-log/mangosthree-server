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

#ifndef MANGOSSERVER_SPELLS_CLASSES_ROGUE_ROGUE_H
#define MANGOSSERVER_SPELLS_CLASSES_ROGUE_ROGUE_H

#include "spells/classes/ClassScripts.h"

#include <vector>

/**
 * @file Rogue.h
 * @brief The rogue's script rows: the list of the folder's mechanic files and their registration.
 *
 * Rogue.cpp holds RegisterRogueScripts and the list of the folder's mechanic files. Every other .cpp under
 * spells/classes/rogue defines Rogue::Register<Mechanic> (the file's name), and RegisterRogueScripts calls each of
 * them, so a new mechanic file is registered without a line here.
 */

/// Registers every rogue row: those of each mechanic file under the folder, in file-name order (Rogue::ScriptFiles).
/// Returns the rows and defaults registered; a row whose key was taken does not change the table, so a caller that
/// finds fewer keys than rows has a duplicate.
uint32 RegisterRogueScripts(SpellHandlerRegistry& registry);

namespace Rogue
{
    using ClassScripts::Row;
    using ClassScripts::RegisterRows;
    using ClassScripts::ScriptFile;
    using ClassScripts::RegisterFiles;
    using ClassScripts::HeldRank;
    using ClassScripts::HeldRankAmount;

    constexpr uint32 STEALTH = 1784;
    constexpr uint32 VANISH_HIDDEN = 11327;         ///< the 3 s of better stealth Vanish (1856) gives
    constexpr uint32 SANCTUARY = 98877;             ///< whoever fights the caster loses him
    constexpr uint32 AMBUSH = 8676;
    constexpr uint32 HEMORRHAGE = 16511;
    constexpr uint32 KIDNEY_SHOT = 408;
    constexpr uint32 GARROTE = 703;
    constexpr uint32 CHEAP_SHOT = 1833;
    constexpr uint32 RUPTURE = 1943;
    constexpr uint32 DEADLY_POISON = 2818;
    constexpr uint32 SHIV = 5938;
    constexpr uint32 SHIV_STRIKE = 5940;
    constexpr uint32 EXPOSE_ARMOR = 8647;
    constexpr uint32 INSTANT_POISON = 8680;
    constexpr uint32 WOUND_POISON = 13218;

    /// Every mechanic file under the folder, by file name: each .cpp under spells/classes/rogue but Rogue.cpp, as
    /// src/game/CMakeLists.txt found them at configure time.
    std::vector<ScriptFile> const& ScriptFiles();
}

#endif
