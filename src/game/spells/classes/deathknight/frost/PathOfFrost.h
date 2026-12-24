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

#ifndef MANGOSSERVER_SPELLS_CLASSES_DEATHKNIGHT_PATHOFFROST_H
#define MANGOSSERVER_SPELLS_CLASSES_DEATHKNIGHT_PATHOFFROST_H

#include "spells/classes/deathknight/DeathKnight.h"

/**
 * @file PathOfFrost.h
 * @brief Path of Frost: the ids of PathOfFrost.cpp.
 *
 * Path of Frost (3714, Frost skill line) walks on water; with the Glyph of Path of Frost (59307) the death knight also
 * falls from greater heights: while Path of Frost is on him he holds 93061 (safe fall, 15 yards), which goes with it.
 * The client's interrupt flags of 3714 end it on damage; the engine handles that.
 */

namespace DeathKnight
{
    /// Registers the aura's apply and remove rows on `registry`; answers 2, the rows registered.
    uint32 RegisterPathOfFrost(SpellHandlerRegistry& registry);

    uint32 const PATH_OF_FROST = 3714;
    uint32 const GLYPH_OF_PATH_OF_FROST = 59307;
    uint32 const PATH_OF_FROST_SAFE_FALL = 93061;
}

#endif
