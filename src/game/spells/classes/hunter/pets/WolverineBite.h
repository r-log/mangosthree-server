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

#ifndef MANGOSSERVER_SPELLS_CLASSES_HUNTER_PETS_WOLVERINEBITE_H
#define MANGOSSERVER_SPELLS_CLASSES_HUNTER_PETS_WOLVERINEBITE_H

#include "Platform/Define.h"

class SpellHandlerRegistry;

/**
 * @file WolverineBite.h
 * @brief Wolverine Bite is usable only after the pet's critical strike: the leaves of WolverineBite.cpp.
 *
 * The client gives the spell no aura state, only the proc data of a critical hit. The mark of the strike is kept in the
 * script word of a passive every hunter pet holds, 34666, whose proc flags take white hits and abilities. The world's
 * proc row of 34666 asks for a critical hit.
 */

namespace Hunter
{
    /// Registers the CheckProc row of 34666 and the CheckCast and AfterCast rows of 53508.
    uint32 RegisterWolverineBite(SpellHandlerRegistry& registry);

    /// Whether a strike marked at `markMs` still allows the cast at `nowMs`: 10 s, a chosen
    /// time, as neither the client's data nor a capture gives one. A mark of 0 is none.
    bool WolverineMarkHolds(uint32 markMs, uint32 nowMs);
}

#endif
