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
 * @brief Lava Lash (60103): the off-hand rule, the damage bonuses, the end of Searing Flames, the spread of Flame Shock
 * and the Static Shock roll: the leaves of LavaLash.cpp.
 *
 * Lava Lash strikes with the off-hand weapon for 260 percent of its damage (effect 0) and deals 40 percent more
 * (effect 1, a dummy) when that weapon holds the Flametongue enchantment. Improved Lava Lash (77700, 77701) adds its
 * effect 1's 10 / 20 percent for each stack of the shaman's Searing Flames (77661) on the target, in the same sum as
 * the Flametongue percent; the hit ends those stacks and, with a rank held, spreads the shaman's Flame Shock (8050)
 * from the target to up to four enemies within 12 yards that hold none of his and are under no control that damage
 * breaks (Polymorph and Sap stop it, Hammer of Justice does not), each given a
 * fresh Flame Shock whose direct damage is skipped (a pre-hit row on 8050 keyed on the trigger spell). LavaLash.cpp
 * registers a cast check that refuses the cast without an off-hand weapon (a shield is none), the done-damage row, the
 * after-hit row (the end of the stacks, the spread, Static Shock's orb: StaticShock.h) and that pre-hit row.
 */

namespace Shaman
{
    /// Registers the cast check, the done-damage row and the after-hit row of Lava Lash (60103) and the pre-hit row of
    /// Flame Shock (8050) on `registry`; answers 4, the rows registered.
    uint32 RegisterLavaLash(SpellHandlerRegistry& registry);

    /// The done multiplier Lava Lash's hit takes: 100 percent, plus `percent` when the off-hand weapon holds the
    /// Flametongue enchantment, plus `perStack` for each of `stacks` Searing Flames stacks, over 100.
    float LavaLashBonus(bool flametongueOffHand, int32 percent, uint32 stacks, int32 perStack);

    /// Whether Lava Lash may be cast: the caster wields an off-hand weapon.
    bool LavaLashCastable(bool offHandWeapon);

    /// Whether the spread gives a unit a Flame Shock: it holds none of the shaman's, is under no control effect that
    /// damage breaks (`controlled`) and is not the unit Lava Lash hit.
    bool SpreadTakes(bool holdsHisShock, bool controlled, bool isTarget);

    /// How many enemies the spread reaches: 4.
    uint32 SpreadCount();
}

#endif
