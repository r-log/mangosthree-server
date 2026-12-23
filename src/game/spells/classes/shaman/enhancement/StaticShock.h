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

#ifndef MANGOSSERVER_SPELLS_CLASSES_SHAMAN_ENHANCEMENT_STATICSHOCK_H
#define MANGOSSERVER_SPELLS_CLASSES_SHAMAN_ENHANCEMENT_STATICSHOCK_H

#include "spells/classes/shaman/Shaman.h"
#include "spells/SpellScriptHooks.h"

/**
 * @file StaticShock.h
 * @brief Static Shock (51525, 51526, 51527): the Lightning Shield orb a Stormstrike, a Lava Lash or a Primal Strike
 * gives: the leaves of StaticShock.cpp.
 *
 * The talent's chance (15, 30 or 45 percent by rank) is one roll for each use of the ability, and the orb costs the
 * shield no charge. The engine rolls a proc once for each hit, so two hits of one Stormstrike would give two rolls
 * and the talent's own proc type matches none of the three abilities; the rows here roll for the ability instead.
 * StaticShock.cpp registers an after-hit row on Stormstrike's main-hand hit (32175) and on Primal Strike (73899);
 * Stormstrike's off-hand hit (32176) has none. Lava Lash's row (LavaLash.cpp) calls StaticShockOnHit. A Stormstrike
 * with an off-hand weapon rolls a second time, for the off hand, when its first roll fails, so that one cast never
 * gives two orbs. The orb (26364) is cast as the shield's own proc: its hit starts no procs and the shield's charges
 * are untouched.
 */

namespace Shaman
{
    /// Registers the after-hit rows of Stormstrike's main-hand hit (32175) and of Primal Strike (73899) on `registry`;
    /// answers 2, the rows registered.
    uint32 RegisterStaticShock(SpellHandlerRegistry& registry);

    /// The rolls the use of an ability makes: 2 for Stormstrike's main-hand hit (32175) of a shaman who wields an
    /// off-hand weapon, else 1.
    uint32 StaticShockRolls(uint32 procSpell, bool offHandWeapon);

    /// Whether the orb fires: the shaman holds a Lightning Shield (`shield`), the talent's `chance` is above 0, and
    /// `roll1` (0 to 99) is below it, or, when `rolls` is 2 or more, `roll2` is.
    bool StaticShockFires(bool shield, int32 chance, int32 roll1, int32 roll2, uint32 rolls);

    /// The orb of a hit of the caster's: for a damage hit on a living target, when the caster holds the talent and a
    /// Lightning Shield, `rolls` tries at the talent's chance (the second made only when the first fails); on a win the
    /// orb (26364) is cast at the target as a proc of the shield.
    void StaticShockOnHit(AfterHitContext& ctx, uint32 rolls);
}

#endif
