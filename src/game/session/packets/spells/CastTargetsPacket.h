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

#ifndef MANGOS_H_CASTTARGETSPACKET
#define MANGOS_H_CASTTARGETSPACKET

#include "Platform/Define.h"

class ByteBuffer;
class SpellCastTargets;

/// The bytes a target string takes on the wire, its terminator among them (the client's fixed array).
uint32 const CAST_TARGET_STRING_SIZE = 128;

/// Writes a cast's targets: the mask, then its unit, game object or corpse target, its item, its
/// source, its destination and its string, each when the mask names it; an empty packed guid stands
/// for a named unit, game object or item that is gone.
void WriteCastTargets(ByteBuffer& data, SpellCastTargets const& targets);

#endif
