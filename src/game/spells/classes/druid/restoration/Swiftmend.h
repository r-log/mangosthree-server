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

#ifndef MANGOSSERVER_SPELLS_CLASSES_DRUID_RESTORATION_SWIFTMEND_H
#define MANGOSSERVER_SPELLS_CLASSES_DRUID_RESTORATION_SWIFTMEND_H

#include "spells/classes/druid/Druid.h"

/**
 * @file Swiftmend.h
 * @brief Swiftmend (18562): the rows of Swiftmend.cpp.
 *
 * Swiftmend heals for its own value and spell power share. It then uses up the Rejuvenation (774, 70691, 90801) or
 * Regrowth (8936) on the target with the least time left, of any druid and his own on a tie; with Glyph of Swiftmend
 * (54824) none is used. The finished heal, with its critical strike, overheal and absorbed part, is what
 * Efflorescence (Efflorescence.h) and the tier 12 four piece bonus (99015) work from.
 */

namespace Druid
{
    /// Registers Swiftmend's rows on `registry`: the after-hit row of 18562 and the target row of 99017; answers 2.
    uint32 RegisterSwiftmend(SpellHandlerRegistry& registry);
}

#endif
