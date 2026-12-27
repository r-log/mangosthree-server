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

#ifndef MANGOSSERVER_SPELLS_CLASSES_ROGUE_COMBAT_SHIV_H
#define MANGOSSERVER_SPELLS_CLASSES_ROGUE_COMBAT_SHIV_H

#include "spells/classes/rogue/Rogue.h"

class Unit;

/**
 * @file Shiv.h
 * @brief Shiv: the off-hand rule, the off hand's poison and the strike after it, and no critical strike of that poison.
 */

namespace Rogue
{
    /// Whether `caster` is in the middle of his Shiv (5938), so that what lands now is its own.
    bool ShivCasts(Unit const& caster);

    /// Whether Shiv may be cast: a player wields an off-hand weapon; any other caster has no such rule.
    bool ShivCastable(bool playerCaster, bool offHandWeapon);

    /// Shiv's cast check and dummy effect and the critical chance rows of Instant and Wound Poison; answers 4.
    uint32 RegisterShiv(SpellHandlerRegistry& registry);
}

#endif
