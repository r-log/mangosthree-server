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

#ifndef MANGOSSERVER_SPELLS_CLASSES_ROGUE_SUBTLETY_HEMORRHAGEBLEED_H
#define MANGOSSERVER_SPELLS_CLASSES_ROGUE_SUBTLETY_HEMORRHAGEBLEED_H

#include "Platform/Define.h"

class SpellHandlerRegistry;

/**
 * @file HemorrhageBleed.h
 * @brief Glyph of Hemorrhage (56807): the bleed (89775) a Hemorrhage leaves.
 */

namespace Rogue
{
    /// A tick of the glyph's bleed: `percent` of the hit's damage shared over `ticks`, to the nearest.
    int32 HemorrhageBleedTick(uint32 damage, int32 percent, uint32 ticks);

    /// The AfterHit row of 16511 and the CheckProc row of the glyph; answers 2.
    uint32 RegisterHemorrhageBleed(SpellHandlerRegistry& registry);
}

#endif
