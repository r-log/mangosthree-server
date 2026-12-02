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

#ifndef MANGOSSERVER_SPELLS_CLASSES_MAGE_ARCANE_CONJUREREFRESHMENT_H
#define MANGOSSERVER_SPELLS_CLASSES_MAGE_ARCANE_CONJUREREFRESHMENT_H

#include "spells/classes/mage/Mage.h"

/**
 * @file ConjureRefreshment.h
 * @brief The leaves ConjureRefreshment.cpp defines for the files and tests that call them.
 */

namespace Mage
{
    /// The conjured food Conjure Refreshment (42955) makes for a target of `level`: Conjured Mana Cookie (65500) below
    /// 44, Brownie (65515) below 54, Cupcake (65516) below 64, Lollipop (65517) below 65, Biscuit (34062) below 74, Pie
    /// (43518) below 80, Strudel (43523) below 85, Cake (65499) from 85. Defined in ConjureRefreshment.cpp.
    uint32 ConjuredRefreshmentFor(uint32 level);
}

#endif
