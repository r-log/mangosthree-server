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

#ifndef MANGOSSERVER_SPELLS_CLASSES_MAGE_ARCANE_FOCUSMAGIC_H
#define MANGOSSERVER_SPELLS_CLASSES_MAGE_ARCANE_FOCUSMAGIC_H

#include "spells/classes/mage/Mage.h"

/**
 * @file FocusMagic.h
 * @brief The leaves FocusMagic.cpp defines for the files and tests that call them.
 */

namespace Mage
{
    /// Focus Magic (54646): the unit that casts its buff (54648: +3% spell crit for 10 s) when it procs for `holder`, the
    /// unit Focus Magic is on, and the unit the buff lands on, since 54648's one effect is at its caster: `focusCaster`,
    /// the mage who cast Focus Magic. NULL, so the proc fails and nobody gains the buff, when he cannot be found, is dead,
    /// is on another map than `holder` (whose map's update runs the proc) or is `holder` itself. Defined in
    /// FocusMagic.cpp.
    Unit* FocusMagicBuffCaster(Unit const& holder, Unit* focusCaster);
}

#endif
