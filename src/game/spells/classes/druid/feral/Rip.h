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

#ifndef MANGOSSERVER_SPELLS_CLASSES_DRUID_FERAL_RIP_H
#define MANGOSSERVER_SPELLS_CLASSES_DRUID_FERAL_RIP_H

#include "spells/classes/druid/Druid.h"

/**
 * @file Rip.h
 * @brief Rip (1079): its attack power share and Glyph of Bloodletting, which lengthens it.
 */

namespace Druid
{
    /// The attack power share of one Rip tick: 0.0207 of the attack power for each combo point, rounded.
    int32 RipAttackPowerPart(float attackPower, uint32 comboPoints);

    /// The milliseconds one Shred or Mangle adds to a Rip that glyph has lengthened by `alreadyMs`: `stepSeconds`, at
    /// most `mostSeconds` in all; 0 at the limit.
    int32 BloodlettingMs(int32 alreadyMs, int32 stepSeconds, int32 mostSeconds);

    /// The amount row of Rip and the after-hit rows of Shred and Mangle (Cat); answers 3.
    uint32 RegisterRip(SpellHandlerRegistry& registry);
}

#endif
