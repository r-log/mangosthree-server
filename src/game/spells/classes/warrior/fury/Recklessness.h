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

#ifndef MANGOSSERVER_SPELLS_CLASSES_WARRIOR_RECKLESSNESS_H
#define MANGOSSERVER_SPELLS_CLASSES_WARRIOR_RECKLESSNESS_H

#include "spells/classes/warrior/arms/Retaliation.h"

/**
 * @file Recklessness.h
 * @brief Recklessness's Disciplines Excluded: the id of Recklessness.cpp.
 *
 * Recklessness.cpp registers one row, the after-cast row of Recklessness (1719): Disciplines Excluded (98836, in
 * Retaliation.h) on the warrior, as the retail 4.3.4 sniff (build 15595, 2012-05-28) puts it on in the same
 * millisecond as every Recklessness. Patch 4.2.0 also names Deadly Calm with Recklessness; that is the Arms talent's.
 */

namespace Warrior
{
    /// Registers Recklessness's row on `registry`; answers 1, the rows registered.
    uint32 RegisterRecklessness(SpellHandlerRegistry& registry);

    /// Recklessness.
    uint32 const RECKLESSNESS = 1719;
}

#endif
