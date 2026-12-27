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

#ifndef MANGOSSERVER_SPELLS_CLASSES_HUNTER_SERPENTSPREAD_H
#define MANGOSSERVER_SPELLS_CLASSES_HUNTER_SERPENTSPREAD_H

#include "spells/classes/hunter/Hunter.h"

/**
 * @file SerpentSpread.h
 * @brief Serpent Spread (87934, 87935): Multi-Shot puts a short Serpent Sting on everybody it hits.
 *
 * A unit Multi-Shot damages gets 88453 (6 s) or 88466 (9 s), which renews it when he has put it there already. A unit
 * that carries his long sting (1978) gets no second one: the 1978 is raised to the short sting's time when less is
 * left. The spread sting's cast keeps the unit it was aimed at alone, since the client's target mode of 88453 is an area
 * without a radius. SerpentSpread.cpp registers one after-hit and one select-targets row.
 */

namespace Hunter
{
    /// What Multi-Shot adds to his own long sting that has `left` ms: up to `spreadMs`, 0 when it has as much.
    int32 SpreadRaise(int32 left, int32 spreadMs);
    /// Registers the after-hit row of Multi-Shot and the select-targets row of 88453 on `registry`; answers 2, the rows
    /// registered.
    uint32 RegisterSerpentSpread(SpellHandlerRegistry& registry);
}

#endif
