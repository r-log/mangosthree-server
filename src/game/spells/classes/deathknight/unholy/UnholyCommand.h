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

#ifndef MANGOSSERVER_SPELLS_CLASSES_DEATHKNIGHT_UNHOLYCOMMAND_H
#define MANGOSSERVER_SPELLS_CLASSES_DEATHKNIGHT_UNHOLYCOMMAND_H

#include "spells/classes/deathknight/DeathKnight.h"

/**
 * @file UnholyCommand.h
 * @brief Unholy Command: the ids and rows of UnholyCommand.cpp.
 *
 * A kill that gives experience or honor ends Death Grip's cooldown, at the rank's proc chance (49588 half of the
 * time, 49589 always). The engine asks for the kill and for its reward before the script.
 */

namespace DeathKnight
{
    /// Registers each rank's on-proc row; answers 2.
    uint32 RegisterUnholyCommand(SpellHandlerRegistry& registry);

    uint32 const UNHOLY_COMMAND_RANK_1 = 49588;
    uint32 const UNHOLY_COMMAND_RANK_2 = 49589;
}

#endif
