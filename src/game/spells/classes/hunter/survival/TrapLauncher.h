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

#ifndef MANGOSSERVER_SPELLS_CLASSES_HUNTER_SURVIVAL_TRAPLAUNCHER_H
#define MANGOSSERVER_SPELLS_CLASSES_HUNTER_SURVIVAL_TRAPLAUNCHER_H

#include "entities/unit/UnitDefines.h"
#include "Platform/Define.h"

class SpellHandlerRegistry;

/**
 * @file TrapLauncher.h
 * @brief Trap Launcher (77769) and its hidden second half (82946), which together swap all five traps for their
 * launched forms.
 */

namespace Hunter
{
    /// The rows of Trap Launcher and of the two launched traps its own effects do not name.
    uint32 RegisterTrapLauncher(SpellHandlerRegistry& registry);

    /// Whether removing Trap Launcher with `mode` takes its second half off too. A recast replaces the old holder
    /// (AURA_REMOVE_BY_STACK) after the new cast has already put the second half on, which then stays.
    inline bool TrapLauncherEnds(AuraRemoveMode mode)
    {
        return mode != AURA_REMOVE_BY_STACK;
    }
}

#endif
