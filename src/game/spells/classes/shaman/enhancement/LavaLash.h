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

#ifndef MANGOSSERVER_SPELLS_CLASSES_SHAMAN_ENHANCEMENT_LAVALASH_H
#define MANGOSSERVER_SPELLS_CLASSES_SHAMAN_ENHANCEMENT_LAVALASH_H

#include "spells/classes/shaman/Shaman.h"

/**
 * @file LavaLash.h
 * @brief Lava Lash (60103): the off-hand rule, the Flametongue bonus and the Static Shock roll: the leaves of
 * LavaLash.cpp.
 *
 * Lava Lash strikes with the off-hand weapon for 260 percent of its damage (effect 0) and deals 40 percent more
 * (effect 1, a dummy) when that weapon holds the Flametongue enchantment. LavaLash.cpp registers a cast check that
 * refuses the cast without an off-hand weapon (a shield is none), a done-damage row for the bonus and an after-hit row
 * that rolls Static Shock's orb (StaticShock.h).
 */

namespace Shaman
{
    /// Registers the cast check, the done-damage row and the after-hit row of Lava Lash (60103) on `registry`; answers
    /// 3, the rows registered.
    uint32 RegisterLavaLash(SpellHandlerRegistry& registry);

    /// The done multiplier Lava Lash's hit takes: `percent` more than 1 when the off-hand weapon holds the Flametongue
    /// enchantment, 1 otherwise.
    float LavaLashBonus(bool flametongueOffHand, int32 percent);

    /// Whether Lava Lash may be cast: the caster wields an off-hand weapon.
    bool LavaLashCastable(bool offHandWeapon);
}

#endif
