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

#ifndef MANGOSSERVER_SPELLS_CLASSES_WARLOCK_EYEOFKILROGG_H
#define MANGOSSERVER_SPELLS_CLASSES_WARLOCK_EYEOFKILROGG_H

#include "spells/classes/warlock/Warlock.h"

/**
 * @file EyeOfKilrogg.h
 * @brief Glyph of Eye of Kilrogg: the Eye moves 50% faster and flies where flying mounts may.
 *
 * EyeOfKilrogg.cpp registers one row, at the aura-apply hook of Eye of Kilrogg (126), whose aura follows the summon.
 * A warlock who holds the glyph (58081) has the Eye take its run speed, the client's passive 2585 with the glyph's
 * value on its speed effect (its other two effects, a stealth and a slow fall, are taken off again), and, where he
 * may fly, its flight passive 58083.
 */

namespace Warlock
{
    /// Registers Eye of Kilrogg's row on `registry`; answers 1, the rows registered.
    uint32 RegisterEyeOfKilrogg(SpellHandlerRegistry& registry);
}

#endif
